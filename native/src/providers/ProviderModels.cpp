#include "Providers.h"

#include "LanguageStore.h"

#include "ProviderInternal.h"
#include "SettingsStore.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <map>

using nlohmann::json;

static std::string LowerCopy(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
    return static_cast<char>(std::tolower(ch));
  });
  return text;
}

static bool ArrayHasVision(const json& value) {
  if (!value.is_array()) {
    return false;
  }
  for (const auto& item : value) {
    if (!item.is_string()) {
      continue;
    }
    std::string text = LowerCopy(item.get<std::string>());
    if (text == "image" || text == "vision" || text == "video" || text == "audio" || text == "file") {
      return true;
    }
  }
  return false;
}

static bool NameLooksMultimodal(const std::string& rawId) {
  std::string id = LowerCopy(rawId);
  const char* marks[] = {
      "vision", "multimodal", "-vl", "vl-", "gpt-4o", "gpt-4.1", "gpt-5", "gpt-6",
      "gemini", "claude-3", "claude-4", "claude-sonnet", "claude-opus", "pixtral",
      "qwen-vl", "qwen2-vl", "qwen2.5-vl", "nova", "grok-2-vision", "grok-4", "flash"};
  for (const char* mark : marks) {
    if (id.find(mark) != std::string::npos) {
      return true;
    }
  }
  return false;
}

static ModelInfo MakeModel(const std::string& id, const std::string& displayName, bool multimodal, const std::string& source) {
  ModelInfo model;
  model.id = id;
  model.displayName = displayName.empty() ? id : displayName;
  model.multimodal = multimodal;
  model.modalitySource = source;
  return model;
}

std::string ModelsUrlFromChat(const std::string& chatUrl) {
  std::string url = chatUrl;
  const std::string suffix = "/chat/completions";
  if (url.size() >= suffix.size() && url.compare(url.size() - suffix.size(), suffix.size(), suffix) == 0) {
    url.replace(url.size() - suffix.size(), suffix.size(), "/models");
  }
  return url;
}

std::string NormalizeChatUrl(const std::string& url) {
  if (url.empty()) {
    return url;
  }
  if (url.find("/chat/completions") != std::string::npos) {
    return url;
  }
  if (!url.empty() && url.back() == '/') {
    return url + "chat/completions";
  }
  if (url.size() >= 3 && url.compare(url.size() - 3, 3, "/v1") == 0) {
    return url + "/chat/completions";
  }
  return url + "/v1/chat/completions";
}

bool IsOpenAiCompatProvider(const std::string& providerId) {
  return providerId == "deepseek" || providerId == "kimi" || providerId == "openai" || providerId == "aliyun" ||
         providerId == "aws" || providerId == "groq" || providerId == "mistral" || providerId == "openrouter" ||
         providerId == "xai" || providerId == "custom";
}

std::vector<ModelInfo> ParseModelList(const std::string& body) {
  std::vector<ModelInfo> models;
  try {
    json parsed = json::parse(body);
    json rows = json::array();
    if (parsed.contains("data") && parsed["data"].is_array()) {
      rows = parsed["data"];
    } else if (parsed.contains("models") && parsed["models"].is_array()) {
      rows = parsed["models"];
    }
    for (const auto& item : rows) {
      if (!item.is_object()) {
        continue;
      }
      std::string id = item.value("id", "");
      if (id.empty()) {
        id = item.value("name", "");
      }
      if (id.rfind("models/", 0) == 0) {
        id = id.substr(7);
      }
      if (id.empty()) {
        continue;
      }
      std::string displayName = item.value("displayName", item.value("display_name", id));
      bool multimodal = false;
      std::string source = "名称推断";
      if (item.contains("architecture") && item["architecture"].is_object()) {
        if (ArrayHasVision(item["architecture"].value("input_modalities", json::array()))) {
          multimodal = true;
          source = "模型列表";
        } else if (item["architecture"].contains("input_modalities")) {
          source = "模型列表";
        }
      }
      if (!multimodal && ArrayHasVision(item.value("input_modalities", json::array()))) {
        multimodal = true;
        source = "模型列表";
      }
      if (!multimodal && ArrayHasVision(item.value("modalities", json::array()))) {
        multimodal = true;
        source = "模型列表";
      }
      if (item.contains("capabilities") && item["capabilities"].is_object()) {
        const auto& capabilities = item["capabilities"];
        if (capabilities.value("vision", false) || capabilities.value("completion_vision", false)) {
          multimodal = true;
          source = "模型列表";
        }
      }
      if (!multimodal && source != "模型列表" && NameLooksMultimodal(id)) {
        multimodal = true;
      }
      models.push_back(MakeModel(id, displayName, multimodal, source));
    }
  } catch (...) {
  }
  return models;
}

static std::vector<ModelInfo> FallbackModels(const std::string& providerId) {
  if (providerId == "deepseek") {
    return {MakeModel("deepseek-flash", "deepseek-flash", true, "内置目录")};
  }
  if (providerId == "kimi") {
    return {MakeModel("kimi-k3.2-flash", "kimi-k3.2-flash", true, "内置目录")};
  }
  if (providerId == "gemini" || providerId == "google") {
    return {MakeModel("gemini-2.0-flash", "gemini-2.0-flash", true, "内置目录")};
  }
  if (providerId == "openai") {
    return {MakeModel("gpt-4o-mini", "gpt-4o-mini", true, "内置目录")};
  }
  if (providerId == "claude") {
    return {MakeModel("claude-3-5-sonnet-latest", "claude-3-5-sonnet-latest", true, "内置目录")};
  }
  if (providerId == "aliyun") {
    return {MakeModel("qwen-plus", "qwen-plus", false, "内置目录"), MakeModel("qwen-vl-plus", "qwen-vl-plus", true, "内置目录")};
  }
  if (providerId == "aws") {
    return {MakeModel("amazon.nova-lite-v1:0", "amazon.nova-lite-v1:0", true, "内置目录")};
  }
  if (providerId == "groq") {
    return {MakeModel("llama-3.3-70b-versatile", "llama-3.3-70b-versatile", false, "内置目录")};
  }
  if (providerId == "mistral") {
    return {MakeModel("mistral-small-latest", "mistral-small-latest", true, "内置目录")};
  }
  if (providerId == "openrouter") {
    return {MakeModel("openai/gpt-4o-mini", "openai/gpt-4o-mini", true, "内置目录")};
  }
  if (providerId == "xai") {
    return {MakeModel("grok-4.7", "grok-4.7", true, "内置目录")};
  }
  return {};
}

static std::string AwsRegion(const SettingsStore& settings) {
  return settings.Get().awsRegion.empty() ? "us-east-1" : settings.Get().awsRegion;
}

static std::string ChatUrlFor(const std::string& providerId, const SettingsStore& settings) {
  if (providerId == "deepseek") return "https://api.deepseek.com/chat/completions";
  if (providerId == "kimi") return "https://api.moonshot.cn/v1/chat/completions";
  if (providerId == "openai") return "https://api.openai.com/v1/chat/completions";
  if (providerId == "aliyun") return "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions";
  if (providerId == "aws") {
    return "https://bedrock-runtime." + AwsRegion(settings) + ".amazonaws.com/openai/v1/chat/completions";
  }
  if (providerId == "groq") return "https://api.groq.com/openai/v1/chat/completions";
  if (providerId == "mistral") return "https://api.mistral.ai/v1/chat/completions";
  if (providerId == "openrouter") return "https://openrouter.ai/api/v1/chat/completions";
  if (providerId == "xai") return "https://api.grok.com/v1/chat/completions";
  if (providerId == "custom") return NormalizeChatUrl(settings.Get().customUrl);
  if (providerId == "local") return settings.Get().localLlmUrl;
  return "";
}

static std::string ModelsUrlFor(const std::string& providerId, const SettingsStore& settings, const KeyStore& keyStore) {
  if (providerId == "gemini" || providerId == "google") {
    return "https://generativelanguage.googleapis.com/v1beta/models?key=" + keyStore.GetKey("gemini");
  }
  if (providerId == "claude") {
    return "https://api.anthropic.com/v1/models";
  }
  if (providerId == "aws") {
    return "https://bedrock-mantle." + AwsRegion(settings) + ".api.aws/v1/models";
  }
  if (providerId == "deepseek") {
    return "https://api.deepseek.com/models";
  }
  if (providerId == "xai") {
    return "https://api.grok.com/v1/language-models";
  }
  return ModelsUrlFromChat(ChatUrlFor(providerId, settings));
}

std::string ProviderHub::SelectedModel(const std::string& providerId) const {
  if (providerId == "custom" && !settings_.Get().customModel.empty()) {
    return settings_.Get().customModel;
  }
  if (settings_.Get().providerModels.contains(providerId) && settings_.Get().providerModels[providerId].is_string()) {
    std::string saved = settings_.Get().providerModels[providerId].get<std::string>();
    if (!saved.empty()) {
      return saved;
    }
  }
  auto fallback = FallbackModels(providerId);
  if (!fallback.empty()) {
    return fallback[0].id;
  }
  if (providerId == "local") {
    return LocalLlmModel();
  }
  return "";
}

std::vector<ModelInfo> ProviderHub::ListModels(const std::string& providerId) const {
  if (providerId == "demo") {
    return {MakeModel("demo", "演示模式", false, "内置目录")};
  }
  if (providerId == "local") {
    std::string model = LocalLlmModel();
    if (model.empty()) {
      return {};
    }
    return {MakeModel(model, model, NameLooksMultimodal(model), "本机探测")};
  }

  std::string url = ModelsUrlFor(providerId, settings_, keyStore_);
  std::map<std::string, std::string> headers;
  if (providerId == "claude") {
    headers["x-api-key"] = keyStore_.GetKey("claude");
    headers["anthropic-version"] = "2023-06-01";
  } else if (providerId != "gemini" && providerId != "google") {
    std::string key = keyStore_.GetKey(providerId);
    if (!key.empty()) {
      headers["Authorization"] = "Bearer " + key;
    }
  }
  auto response = httpClient_.Get(url, headers, 8000);
  auto models = ParseModelList(response.body);
  if (!models.empty()) {
    return models;
  }
  return FallbackModels(providerId);
}

ProviderResult ProviderHub::TestLink(const std::string& providerId) const {
  ProviderResult result;
  if (providerId == "demo") {
    result.ok = true;
    result.text = SharedLanguages().Text("linkDemo");
    return result;
  }
  if (providerId == "local") {
    if (LocalLlmAvailable()) {
      result.ok = true;
      result.text = SharedLanguages().Text("linkLocalOk");
      if (!LocalLlmModel().empty()) {
        result.text += " " + SharedLanguages().Text("linkLocalModel") + LocalLlmModel();
      }
      return result;
    }
    result.error = SharedLanguages().Text("linkLocalMissing");
    return result;
  }
  if (providerId != "custom" && !keyStore_.HasKey(providerId == "google" ? "gemini" : providerId)) {
    result.error = SharedLanguages().Text("linkKeyMissing");
    return result;
  }
  if (providerId == "custom" && settings_.Get().customUrl.empty()) {
    result.error = SharedLanguages().Text("linkCustomMissing");
    return result;
  }

  auto models = ListModels(providerId);
  if (!models.empty() && models[0].modalitySource != "内置目录") {
    int multimodalCount = 0;
    for (const auto& model : models) {
      if (model.multimodal) {
        multimodalCount += 1;
      }
    }
    result.ok = true;
    result.text = SharedLanguages().Text("linkOkModels") + " " + std::to_string(models.size()) + " / " +
                  std::to_string(multimodalCount);
    return result;
  }

  TranslateRequest request;
  request.text = "hello";
  request.sourceLang = "en";
  request.targetLang = "zh";
  auto translated = Translate(providerId == "google" ? "gemini" : providerId, request);
  if (translated.ok) {
    result.ok = true;
    result.text = SharedLanguages().Text("linkOkTranslate");
    return result;
  }
  result.error = translated.error.empty() ? SharedLanguages().Text("linkFail") : translated.error;
  return result;
}
