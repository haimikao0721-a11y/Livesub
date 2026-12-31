#include "Providers.h"

#include "AppPaths.h"
#include "JsonUtil.h"

#include <nlohmann/json.hpp>
#include <sstream>

using nlohmann::json;

static std::string LangName(const std::string& code) {
  if (code == "zh") return "中文";
  if (code == "en") return "英语";
  if (code == "ja") return "日语";
  if (code == "auto") return "自动检测";
  return code;
}

ProviderHub::ProviderHub(KeyStore& keyStore, HttpClient& httpClient)
    : keyStore_(keyStore), httpClient_(httpClient) {}

std::vector<ProviderInfo> ProviderHub::ListProviders() const {
  return {
      {"deepseek", "DeepSeek", "低", "默认识别/翻译/漫画看图，费用较低", true, true, true},
      {"kimi", "Kimi", "低到中", "适合翻译和漫画看图，语音识别需另配", false, true, true},
      {"gemini", "Gemini", "中", "实时识别相对便宜，可覆盖识别和翻译", true, true, true},
      {"openai", "OpenAI", "中到高", "接入简单，多语言稳，实时识别更贵", true, true, true},
      {"claude", "Claude", "中到高", "可作为用户自选翻译/看图服务", false, true, true},
      {"aliyun", "阿里云", "低到中", "中文实时识别常见，按小时计费", true, true, false},
      {"local", "本地模型", "无按次费用", "需自行安装 whisper.cpp 等本地引擎", true, true, true},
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

ProviderResult ProviderHub::DemoAsr(const AsrRequest& request) const {
  ProviderResult result;
  result.ok = true;
  std::ostringstream text;
  text << "demo speech " << request.startMs << "-" << request.endMs;
  result.text = text.str();
  return result;
}

ProviderResult ProviderHub::DemoTranslate(const TranslateRequest& request) const {
  ProviderResult result;
  result.ok = true;
  result.text = "[" + LangName(request.targetLang) + "] " + request.text;
  return result;
}

ProviderResult ProviderHub::DemoManga(const VisionRequest& request) const {
  ProviderResult result;
  result.ok = true;
  MangaBlock block;
  block.x = 0.12;
  block.y = 0.18;
  block.w = 0.36;
  block.h = 0.16;
  block.sourceText = "demo manga text";
  block.translatedText = "[" + LangName(request.targetLang) + "] demo manga text";
  result.blocks.push_back(block);
  result.text = block.translatedText;
  return result;
}

ProviderResult ProviderHub::OpenAiCompatTranslate(
    const std::string& url,
    const std::string& apiKey,
    const std::string& model,
    const TranslateRequest& request) const {
  ProviderResult result;
  if (apiKey.empty()) {
    result.error = "缺少 API 密钥";
    return result;
  }
  json body = {
      {"model", model},
      {"temperature", 0.2},
      {"messages",
       json::array({
           {{"role", "system"},
            {"content",
             "You are a subtitle translator. Translate into the target language. Return only the translated text."}},
           {{"role", "user"},
            {"content", "Source language: " + request.sourceLang + "\nTarget language: " + request.targetLang +
                            "\nText:\n" + request.text}},
       })},
  };
  auto response = httpClient_.PostJson(url, {{"Authorization", "Bearer " + apiKey}}, body.dump());
  if (response.status < 200 || response.status >= 300) {
    result.error = response.error.empty() ? response.body : response.error;
    return result;
  }
  try {
    json parsed = json::parse(response.body);
    result.text = parsed["choices"][0]["message"]["content"].get<std::string>();
    result.ok = !result.text.empty();
  } catch (...) {
    result.error = "翻译响应解析失败";
  }
  return result;
}

ProviderResult ProviderHub::OpenAiCompatVision(
    const std::string& url,
    const std::string& apiKey,
    const std::string& model,
    const VisionRequest& request) const {
  ProviderResult result;
  if (apiKey.empty()) {
    result.error = "缺少 API 密钥";
    return result;
  }
  std::string dataUrl = "data:" + request.mimeType + ";base64," + Base64Encode(request.imageBytes);
  json body = {
      {"model", model},
      {"temperature", 0.2},
      {"messages",
       json::array({
           {{"role", "system"},
            {"content",
             "Read comic text and translate it. Return JSON only: "
             "{\"blocks\":[{\"x\":0.1,\"y\":0.1,\"w\":0.2,\"h\":0.1,\"sourceText\":\"...\",\"translatedText\":\"...\"}]}. "
             "Coordinates are relative 0-1."}},
           {{"role", "user"},
            {"content",
             json::array({
                 {{"type", "text"},
                  {"text", "Source language: " + request.sourceLang + " Target language: " + request.targetLang}},
                 {{"type", "image_url"}, {"image_url", {{"url", dataUrl}}}},
             })}},
       })},
  };
  auto response = httpClient_.PostJson(url, {{"Authorization", "Bearer " + apiKey}}, body.dump());
  if (response.status < 200 || response.status >= 300) {
    result.error = response.error.empty() ? response.body : response.error;
    return result;
  }
  try {
    json parsed = json::parse(response.body);
    std::string content = parsed["choices"][0]["message"]["content"].get<std::string>();
    auto start = content.find('{');
    auto end = content.rfind('}');
    if (start == std::string::npos || end == std::string::npos) {
      result.error = "漫画响应不是 JSON";
      return result;
    }
    json blocksJson = json::parse(content.substr(start, end - start + 1));
    for (const auto& item : blocksJson["blocks"]) {
      MangaBlock block;
      block.x = item.value("x", 0.1);
      block.y = item.value("y", 0.1);
      block.w = item.value("w", 0.3);
      block.h = item.value("h", 0.12);
      block.sourceText = item.value("sourceText", "");
      block.translatedText = item.value("translatedText", "");
      result.blocks.push_back(block);
    }
    result.ok = !result.blocks.empty();
    if (!result.ok) {
      result.error = "未识别到漫画文字";
    }
  } catch (...) {
    result.error = "漫画响应解析失败";
  }
  return result;
}

ProviderResult ProviderHub::ClaudeTranslate(const TranslateRequest& request) const {
  ProviderResult result;
  std::string apiKey = keyStore_.GetKey("claude");
  if (apiKey.empty()) {
    result.error = "缺少 Claude 密钥";
    return result;
  }
  json body = {
      {"model", "claude-3-5-sonnet-latest"},
      {"max_tokens", 800},
      {"messages",
       json::array({{{"role", "user"},
                     {"content", "Translate to " + request.targetLang + " and return only the translation:\n" +
                                     request.text}}})},
  };
  auto response = httpClient_.PostJson(
      "https://api.anthropic.com/v1/messages",
      {{"x-api-key", apiKey}, {"anthropic-version", "2023-06-01"}},
      body.dump());
  if (response.status < 200 || response.status >= 300) {
    result.error = response.error.empty() ? response.body : response.error;
    return result;
  }
  try {
    json parsed = json::parse(response.body);
    result.text = parsed["content"][0]["text"].get<std::string>();
    result.ok = true;
  } catch (...) {
    result.error = "Claude 响应解析失败";
  }
  return result;
}

ProviderResult ProviderHub::ClaudeVision(const VisionRequest& request) const {
  ProviderResult result;
  std::string apiKey = keyStore_.GetKey("claude");
  if (apiKey.empty()) {
    result.error = "缺少 Claude 密钥";
    return result;
  }
  json body = {
      {"model", "claude-3-5-sonnet-latest"},
      {"max_tokens", 1200},
      {"messages",
       json::array({{{"role", "user"},
                     {"content",
                      json::array({
                          {{"type", "image"},
                           {"source",
                            {{"type", "base64"},
                             {"media_type", request.mimeType},
                             {"data", Base64Encode(request.imageBytes)}}}},
                          {{"type", "text"},
                           {"text",
                            "Read comic text, translate to " + request.targetLang +
                                ". Return JSON {\"blocks\":[{\"x\":0.1,\"y\":0.1,\"w\":0.2,\"h\":0.1,"
                                "\"sourceText\":\"...\",\"translatedText\":\"...\"}]}"}},
                      })}}})},
  };
  auto response = httpClient_.PostJson(
      "https://api.anthropic.com/v1/messages",
      {{"x-api-key", apiKey}, {"anthropic-version", "2023-06-01"}},
      body.dump());
  if (response.status < 200 || response.status >= 300) {
    result.error = response.error.empty() ? response.body : response.error;
    return result;
  }
  try {
    json parsed = json::parse(response.body);
    std::string content = parsed["content"][0]["text"].get<std::string>();
    auto start = content.find('{');
    auto end = content.rfind('}');
    json blocksJson = json::parse(content.substr(start, end - start + 1));
    for (const auto& item : blocksJson["blocks"]) {
      MangaBlock block;
      block.x = item.value("x", 0.1);
      block.y = item.value("y", 0.1);
      block.w = item.value("w", 0.3);
      block.h = item.value("h", 0.12);
      block.sourceText = item.value("sourceText", "");
      block.translatedText = item.value("translatedText", "");
      result.blocks.push_back(block);
    }
    result.ok = !result.blocks.empty();
  } catch (...) {
    result.error = "Claude 漫画响应解析失败";
  }
  return result;
}

ProviderResult ProviderHub::GeminiTranslate(const TranslateRequest& request) const {
  ProviderResult result;
  std::string apiKey = keyStore_.GetKey("gemini");
  if (apiKey.empty()) {
    result.error = "缺少 Gemini 密钥";
    return result;
  }
  json body = {
      {"contents",
       json::array({{{"parts", json::array({{{"text", "Translate to " + request.targetLang + ":\n" + request.text}}})}}})},
  };
  std::string url =
      "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.0-flash:generateContent?key=" + apiKey;
  auto response = httpClient_.PostJson(url, {}, body.dump());
  if (response.status < 200 || response.status >= 300) {
    result.error = response.error.empty() ? response.body : response.error;
    return result;
  }
  try {
    json parsed = json::parse(response.body);
    result.text = parsed["candidates"][0]["content"]["parts"][0]["text"].get<std::string>();
    result.ok = true;
  } catch (...) {
    result.error = "Gemini 响应解析失败";
  }
  return result;
}

ProviderResult ProviderHub::GeminiVision(const VisionRequest& request) const {
  ProviderResult result;
  std::string apiKey = keyStore_.GetKey("gemini");
  if (apiKey.empty()) {
    result.error = "缺少 Gemini 密钥";
    return result;
  }
  json body = {
      {"contents",
       json::array({{{"parts",
                      json::array({
                          {{"text",
                            "Read comic text, translate to " + request.targetLang +
                                ". Return JSON {\"blocks\":[{\"x\":0.1,\"y\":0.1,\"w\":0.2,\"h\":0.1,"
                                "\"sourceText\":\"...\",\"translatedText\":\"...\"}]}"}},
                          {{"inline_data",
                            {{"mime_type", request.mimeType}, {"data", Base64Encode(request.imageBytes)}}}},
                      })}}})},
  };
  std::string url =
      "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.0-flash:generateContent?key=" + apiKey;
  auto response = httpClient_.PostJson(url, {}, body.dump());
  if (response.status < 200 || response.status >= 300) {
    result.error = response.error.empty() ? response.body : response.error;
    return result;
  }
  try {
    json parsed = json::parse(response.body);
    std::string content = parsed["candidates"][0]["content"]["parts"][0]["text"].get<std::string>();
    auto start = content.find('{');
    auto end = content.rfind('}');
    json blocksJson = json::parse(content.substr(start, end - start + 1));
    for (const auto& item : blocksJson["blocks"]) {
      MangaBlock block;
      block.x = item.value("x", 0.1);
      block.y = item.value("y", 0.1);
      block.w = item.value("w", 0.3);
      block.h = item.value("h", 0.12);
      block.sourceText = item.value("sourceText", "");
      block.translatedText = item.value("translatedText", "");
      result.blocks.push_back(block);
    }
    result.ok = !result.blocks.empty();
  } catch (...) {
    result.error = "Gemini 漫画响应解析失败";
  }
  return result;
}

ProviderResult ProviderHub::DeepSeekAsr(const AsrRequest& request) const {
  ProviderResult result;
  std::string apiKey = keyStore_.GetKey("deepseek");
  if (apiKey.empty()) {
    result.error = "缺少 DeepSeek 密钥";
    return result;
  }
  std::string boundary = "----LiveSubBoundary7f3a";
  std::string body;
  body += "--" + boundary + "\r\n";
  body += "Content-Disposition: form-data; name=\"file\"; filename=\"chunk.wav\"\r\n";
  body += "Content-Type: audio/wav\r\n\r\n";
  body.append(reinterpret_cast<const char*>(request.wavBytes.data()), request.wavBytes.size());
  body += "\r\n--" + boundary + "--\r\n";
  std::vector<unsigned char> bytes(body.begin(), body.end());
  auto response = httpClient_.PostBytes(
      "https://api.deepseek.com/v1/tools/asr",
      {{"Authorization", "Bearer " + apiKey}},
      "multipart/form-data; boundary=" + boundary,
      bytes);
  if (response.status < 200 || response.status >= 300) {
    result.error = response.error.empty() ? response.body : response.error;
    return result;
  }
  try {
    json parsed = json::parse(response.body);
    result.text = parsed.value("text", "");
    result.ok = !result.text.empty();
    if (!result.ok) {
      result.error = "识别结果为空";
    }
  } catch (...) {
    result.error = "DeepSeek 识别响应解析失败";
  }
  return result;
}

ProviderResult ProviderHub::LocalAsr(const AsrRequest& request) const {
  ProviderResult result;
  if (!LocalAsrAvailable()) {
    result.error = "未安装本地识别引擎";
    return result;
  }
  result.ok = true;
  result.text = "local asr placeholder";
  return result;
}

ProviderResult ProviderHub::LocalTranslate(const TranslateRequest& request) const {
  ProviderResult result = DemoTranslate(request);
  result.text = "[本地] " + request.text;
  return result;
}

ProviderResult ProviderHub::LocalManga(const VisionRequest& request) const {
  if (!LocalOcrAvailable()) {
    return DemoManga(request);
  }
  return DemoManga(request);
}

ProviderResult ProviderHub::Transcribe(const std::string& providerId, const AsrRequest& request) const {
  if (providerId == "demo") return DemoAsr(request);
  if (providerId == "local") return LocalAsr(request);
  if (providerId == "deepseek") return DeepSeekAsr(request);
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
  if (providerId == "local") return LocalTranslate(request);
  if (providerId == "deepseek") {
    return OpenAiCompatTranslate("https://api.deepseek.com/chat/completions", keyStore_.GetKey("deepseek"),
                                 "deepseek-flash", request);
  }
  if (providerId == "kimi") {
    return OpenAiCompatTranslate("https://api.moonshot.cn/v1/chat/completions", keyStore_.GetKey("kimi"),
                                 "kimi-k3.2-flash", request);
  }
  if (providerId == "openai") {
    return OpenAiCompatTranslate("https://api.openai.com/v1/chat/completions", keyStore_.GetKey("openai"),
                                 "gpt-4o-mini", request);
  }
  if (providerId == "claude") return ClaudeTranslate(request);
  if (providerId == "gemini") return GeminiTranslate(request);
  if (providerId == "aliyun") {
    return OpenAiCompatTranslate("https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions",
                                 keyStore_.GetKey("aliyun"), "qwen-plus", request);
  }
  ProviderResult result;
  result.error = "未知翻译服务";
  return result;
}

ProviderResult ProviderHub::ReadManga(const std::string& providerId, const VisionRequest& request) const {
  if (providerId == "demo") return DemoManga(request);
  if (providerId == "local") return LocalManga(request);
  if (providerId == "deepseek") {
    return OpenAiCompatVision("https://api.deepseek.com/chat/completions", keyStore_.GetKey("deepseek"),
                              "deepseek-flash", request);
  }
  if (providerId == "kimi") {
    return OpenAiCompatVision("https://api.moonshot.cn/v1/chat/completions", keyStore_.GetKey("kimi"),
                              "kimi-k3.2-flash", request);
  }
  if (providerId == "openai") {
    return OpenAiCompatVision("https://api.openai.com/v1/chat/completions", keyStore_.GetKey("openai"),
                              "gpt-4o-mini", request);
  }
  if (providerId == "claude") return ClaudeVision(request);
  if (providerId == "gemini") return GeminiVision(request);
  ProviderResult result;
  result.error = "该服务暂不支持漫画看图";
  return result;
}
