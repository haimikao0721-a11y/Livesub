#include "ProviderInternal.h"

#include "JsonUtil.h"
#include "LanguageStore.h"

#include <nlohmann/json.hpp>

using nlohmann::json;

ProviderResult OpenAiCompatTranslate(
    HttpClient& httpClient,
    const std::string& url,
    const std::string& apiKey,
    const std::string& model,
    const TranslateRequest& request) {
  ProviderResult result;
  if (apiKey.empty()) {
    result.error = SharedLanguages().Text("missingApiKey");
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
  auto response = httpClient.PostJson(url, {{"Authorization", "Bearer " + apiKey}}, body.dump());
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

ProviderResult OpenAiCompatVision(
    HttpClient& httpClient,
    const std::string& url,
    const std::string& apiKey,
    const std::string& model,
    const VisionRequest& request) {
  ProviderResult result;
  if (apiKey.empty()) {
    result.error = SharedLanguages().Text("missingApiKey");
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
  auto response = httpClient.PostJson(url, {{"Authorization", "Bearer " + apiKey}}, body.dump());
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

ProviderResult ClaudeTranslate(HttpClient& httpClient, KeyStore& keyStore, const TranslateRequest& request) {
  ProviderResult result;
  std::string apiKey = keyStore.GetKey("claude");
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
  auto response = httpClient.PostJson(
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

ProviderResult ClaudeVision(HttpClient& httpClient, KeyStore& keyStore, const VisionRequest& request) {
  ProviderResult result;
  std::string apiKey = keyStore.GetKey("claude");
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
  auto response = httpClient.PostJson(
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

ProviderResult GeminiTranslate(HttpClient& httpClient, KeyStore& keyStore, const TranslateRequest& request) {
  ProviderResult result;
  std::string apiKey = keyStore.GetKey("gemini");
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
  auto response = httpClient.PostJson(url, {}, body.dump());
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

ProviderResult GeminiVision(HttpClient& httpClient, KeyStore& keyStore, const VisionRequest& request) {
  ProviderResult result;
  std::string apiKey = keyStore.GetKey("gemini");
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
  auto response = httpClient.PostJson(url, {}, body.dump());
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

ProviderResult DeepSeekAsr(HttpClient& httpClient, KeyStore& keyStore, const AsrRequest& request) {
  ProviderResult result;
  std::string apiKey = keyStore.GetKey("deepseek");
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
  auto response = httpClient.PostBytes(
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
