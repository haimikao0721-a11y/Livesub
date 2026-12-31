#include "Providers.h"

#include "AppPaths.h"
#include "LanguageStore.h"
#include "ProviderInternal.h"
#include "SettingsStore.h"

ProviderHub::ProviderHub(KeyStore& keyStore, HttpClient& httpClient, SettingsStore& settings)
    : keyStore_(keyStore), httpClient_(httpClient), settings_(settings) {}

std::vector<ProviderInfo> ProviderHub::ListProviders() const {
  return {
      {"xai", "SpaceXSI", "中到高", "SpaceX Super Intelligence 的 Grok 模型，部分支持看图", false, true, true},
      {"deepseek", "DeepSeek", "低", "默认识别/翻译/漫画看图，费用较低", true, true, true},
      {"kimi", "Kimi", "低到中", "适合翻译和漫画看图，语音识别需另配", false, true, true},
      {"gemini", "Google Gemini", "中", "Google 的识别、翻译和看图服务", true, true, true},
      {"openai", "OpenAI", "中到高", "接入简单，多语言稳，实时识别更贵", true, true, true},
      {"claude", "Claude", "中到高", "可作为用户自选翻译/看图服务", false, true, true},
      {"aliyun", "阿里云", "低到中", "中文实时识别常见，按小时计费", true, true, false},
      {"aws", "AWS Bedrock", "中到高", "用 Bedrock API 密钥接入，按区域调用", false, true, true},
      {"groq", "Groq", "低到中", "OpenAI 兼容接口，适合快速翻译", false, true, false},
      {"mistral", "Mistral", "中", "OpenAI 兼容接口，部分模型支持看图", false, true, true},
      {"openrouter", "OpenRouter", "中", "一个密钥可调用多家模型", false, true, true},
      {"custom", "自定义服务", "自定", "填写兼容 OpenAI 的地址、密钥和模型", false, true, true},
      {"local", "本地大模型", "无按次费用", "可选。电脑带得动时再安装，默认不打包模型", true, true, true},
      {"demo", "演示模式", "免费", "无密钥时用于跑通流程，不调用外网", true, true, true},
  };
}

bool ProviderHub::LocalAsrAvailable() const {
  return FileExists("C:\\whisper\\whisper-cli.exe") || FileExists("whisper-cli.exe") ||
         !GetEnvOrEmpty("LIVESUB_WHISPER").empty();
}

bool ProviderHub::LocalOcrAvailable() const {
  return !GetEnvOrEmpty("LIVESUB_OCR").empty();
}

bool ProviderHub::LocalLlmAvailable() const {
  std::string detectedModel;
  return ProbeLocalLlm(httpClient_, settings_.Get().localLlmUrl, detectedModel);
}

std::string ProviderHub::LocalLlmModel() const {
  if (!settings_.Get().localLlmModel.empty()) {
    return settings_.Get().localLlmModel;
  }
  std::string detectedModel;
  ProbeLocalLlm(httpClient_, settings_.Get().localLlmUrl, detectedModel);
  return detectedModel;
}

ProviderResult ProviderHub::Transcribe(const std::string& providerId, const AsrRequest& request) const {
  if (providerId == "demo") return DemoAsr(request);
  if (providerId == "local") return LocalAsr(LocalAsrAvailable(), request);
  if (providerId == "deepseek") return DeepSeekAsr(httpClient_, keyStore_, request);
  if (providerId == "openai") {
    ProviderResult result;
    result.error = "OpenAI 识别将在填入密钥后按实时接口扩展，当前请改用 DeepSeek 或演示模式";
    return result;
  }
  ProviderResult result;
  result.error = "该服务暂不支持语音识别";
  return result;
}

ProviderResult ProviderHub::Translate(const std::string& providerId, const TranslateRequest& request) const {
  if (providerId == "demo") return DemoTranslate(request);
  if (providerId == "local") {
    return LocalTranslate(httpClient_, settings_.Get().localLlmUrl, LocalLlmModel(), request);
  }
  if (providerId == "claude") return ClaudeTranslate(httpClient_, keyStore_, request);
  if (providerId == "gemini" || providerId == "google") return GeminiTranslate(httpClient_, keyStore_, request);
  if (IsOpenAiCompatProvider(providerId)) {
    std::string url;
    if (providerId == "deepseek") url = "https://api.deepseek.com/chat/completions";
    else if (providerId == "kimi") url = "https://api.moonshot.cn/v1/chat/completions";
    else if (providerId == "openai") url = "https://api.openai.com/v1/chat/completions";
    else if (providerId == "aliyun") url = "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions";
    else if (providerId == "aws") {
      std::string region = settings_.Get().awsRegion.empty() ? "us-east-1" : settings_.Get().awsRegion;
      url = "https://bedrock-runtime." + region + ".amazonaws.com/openai/v1/chat/completions";
    } else if (providerId == "groq") url = "https://api.groq.com/openai/v1/chat/completions";
    else if (providerId == "mistral") url = "https://api.mistral.ai/v1/chat/completions";
    else if (providerId == "openrouter") url = "https://openrouter.ai/api/v1/chat/completions";
    else if (providerId == "xai") url = "https://api.grok.com/v1/chat/completions";
    else url = NormalizeChatUrl(settings_.Get().customUrl);
    std::string key = keyStore_.GetKey(providerId);
    if (providerId == "custom" && key.empty()) {
      key = "custom";
    }
    return OpenAiCompatTranslate(httpClient_, url, key, SelectedModel(providerId), request);
  }
  ProviderResult result;
  result.error = SharedLanguages().Text("unknownTranslate");
  return result;
}

ProviderResult ProviderHub::ReadManga(const std::string& providerId, const VisionRequest& request) const {
  if (providerId == "demo") return DemoManga(request);
  if (providerId == "local") {
    return LocalManga(httpClient_, LocalLlmAvailable(), settings_.Get().localLlmUrl, LocalLlmModel(), request);
  }
  if (providerId == "claude") return ClaudeVision(httpClient_, keyStore_, request);
  if (providerId == "gemini" || providerId == "google") return GeminiVision(httpClient_, keyStore_, request);
  if (IsOpenAiCompatProvider(providerId) && providerId != "groq") {
    std::string url;
    if (providerId == "deepseek") url = "https://api.deepseek.com/chat/completions";
    else if (providerId == "kimi") url = "https://api.moonshot.cn/v1/chat/completions";
    else if (providerId == "openai") url = "https://api.openai.com/v1/chat/completions";
    else if (providerId == "aliyun") url = "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions";
    else if (providerId == "aws") {
      std::string region = settings_.Get().awsRegion.empty() ? "us-east-1" : settings_.Get().awsRegion;
      url = "https://bedrock-runtime." + region + ".amazonaws.com/openai/v1/chat/completions";
    } else if (providerId == "mistral") url = "https://api.mistral.ai/v1/chat/completions";
    else if (providerId == "openrouter") url = "https://openrouter.ai/api/v1/chat/completions";
    else if (providerId == "xai") url = "https://api.grok.com/v1/chat/completions";
    else url = NormalizeChatUrl(settings_.Get().customUrl);
    std::string key = keyStore_.GetKey(providerId);
    if (providerId == "custom" && key.empty()) {
      key = "custom";
    }
    return OpenAiCompatVision(httpClient_, url, key, SelectedModel(providerId), request);
  }
  ProviderResult result;
  result.error = "该服务暂不支持漫画看图";
  return result;
}
