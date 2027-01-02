#include "ProviderInternal.h"

#include "JsonUtil.h"

#include <nlohmann/json.hpp>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

using nlohmann::json;

static std::string ModelsUrl(const std::string& chatUrl) {
  std::string url = chatUrl;
  const std::string suffix = "/chat/completions";
  if (url.size() >= suffix.size() && url.compare(url.size() - suffix.size(), suffix.size(), suffix) == 0) {
    url.replace(url.size() - suffix.size(), suffix.size(), "/models");
  }
  return url;
}

static std::string TagsUrl(const std::string& chatUrl) {
  std::string url = chatUrl;
  auto pos = url.find("/v1/");
  if (pos != std::string::npos) {
    return url.substr(0, pos) + "/api/tags";
  }
  return "";
}

static bool LocalPortOpen(const std::string& chatUrl) {
#ifdef _WIN32
  std::string host = "127.0.0.1";
  int port = 11434;
  auto scheme = chatUrl.find("://");
  std::string rest = scheme == std::string::npos ? chatUrl : chatUrl.substr(scheme + 3);
  auto slash = rest.find('/');
  std::string hostPort = slash == std::string::npos ? rest : rest.substr(0, slash);
  auto colon = hostPort.rfind(':');
  if (colon != std::string::npos) {
    host = hostPort.substr(0, colon);
    port = std::atoi(hostPort.substr(colon + 1).c_str());
  } else if (!hostPort.empty()) {
    host = hostPort;
    port = chatUrl.find("https://") == 0 ? 443 : 80;
  }
  WSADATA data;
  if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
    return false;
  }
  SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (sock == INVALID_SOCKET) {
    WSACleanup();
    return false;
  }
  u_long nonBlock = 1;
  ioctlsocket(sock, FIONBIO, &nonBlock);
  sockaddr_in addr;
  ZeroMemory(&addr, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(static_cast<u_short>(port));
  inet_pton(AF_INET, host.c_str(), &addr.sin_addr);
  connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
  fd_set writeSet;
  FD_ZERO(&writeSet);
  FD_SET(sock, &writeSet);
  timeval timeout;
  timeout.tv_sec = 0;
  timeout.tv_usec = 200000;
  int ready = select(0, nullptr, &writeSet, nullptr, &timeout);
  bool open = false;
  if (ready > 0) {
    int error = 0;
    int errorSize = sizeof(error);
    getsockopt(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &errorSize);
    open = error == 0;
  }
  closesocket(sock);
  WSACleanup();
  return open;
#else
  (void)chatUrl;
  return false;
#endif
}

bool ProbeLocalLlm(HttpClient& httpClient, const std::string& chatUrl, std::string& detectedModel) {
  detectedModel.clear();
  if (!LocalPortOpen(chatUrl)) {
    return false;
  }
  std::string tagsUrl = TagsUrl(chatUrl);
  if (!tagsUrl.empty()) {
    auto tags = httpClient.Get(tagsUrl, {}, 400);
    if (tags.status >= 200 && tags.status < 300) {
      try {
        json body = json::parse(tags.body);
        if (body.contains("models") && body["models"].is_array() && !body["models"].empty()) {
          detectedModel = body["models"][0].value("name", "");
          return true;
        }
        return true;
      } catch (...) {
        return true;
      }
    }
  }
  auto models = httpClient.Get(ModelsUrl(chatUrl), {}, 400);
  if (models.status < 200 || models.status >= 300) {
    return false;
  }
  try {
    json body = json::parse(models.body);
    if (body.contains("data") && body["data"].is_array() && !body["data"].empty()) {
      detectedModel = body["data"][0].value("id", "");
    }
  } catch (...) {
  }
  return true;
}

ProviderResult LocalAsr(bool available, const AsrRequest& request) {
  (void)request;
  ProviderResult result;
  if (!available) {
    result.error = "未安装本地识别引擎。本地大模型是可选项，语音识别仍可继续使用云端或演示模式。";
    return result;
  }
  result.ok = true;
  result.text = "local asr placeholder";
  return result;
}

ProviderResult LocalTranslate(
    HttpClient& httpClient,
    const std::string& url,
    const std::string& model,
    const TranslateRequest& request) {
  ProviderResult result;
  if (url.empty() || model.empty()) {
    result.error = "本地大模型还没有准备好。你可以先运行 scripts/setup-local-llm.ps1，或继续使用云端接口。";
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
  auto response = httpClient.PostJson(url, {}, body.dump());
  if (response.status < 200 || response.status >= 300) {
    result.error = "本地大模型暂时不可用。当前没有生成译文，你可以检查本机模型服务，或改回云端接口。";
    return result;
  }
  try {
    json parsed = json::parse(response.body);
    result.text = parsed["choices"][0]["message"]["content"].get<std::string>();
    result.ok = !result.text.empty();
  } catch (...) {
    result.error = "本地大模型响应解析失败。你可以稍后重试，或改回云端接口。";
  }
  return result;
}

ProviderResult LocalManga(
    HttpClient& httpClient,
    bool available,
    const std::string& url,
    const std::string& model,
    const VisionRequest& request) {
  ProviderResult result;
  if (!available || url.empty() || model.empty()) {
    result.error = "本地大模型还没有准备好。漫画可以改用宽松模式的 OCR 和机器翻译，或继续使用云端看图。";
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
  auto response = httpClient.PostJson(url, {}, body.dump());
  if (response.status < 200 || response.status >= 300) {
    result.error = "当前本地模型没有完成看图。你可以换一个支持看图的本地模型，或改用宽松模式。";
    return result;
  }
  try {
    json parsed = json::parse(response.body);
    std::string content = parsed["choices"][0]["message"]["content"].get<std::string>();
    auto start = content.find('{');
    auto end = content.rfind('}');
    json blocks = json::parse(content.substr(start, end - start + 1));
    for (const auto& item : blocks["blocks"]) {
      MangaBlock block;
      block.x = item.value("x", 0.1);
      block.y = item.value("y", 0.1);
      block.w = item.value("w", 0.3);
      block.h = item.value("h", 0.12);
      block.sourceText = item.value("sourceText", "");
      block.translatedText = item.value("translatedText", block.sourceText);
      result.blocks.push_back(block);
    }
    result.ok = !result.blocks.empty();
    if (!result.ok) {
      result.error = "本地大模型没有识别到漫画文字。你可以换一页再试，或改用宽松模式。";
    }
  } catch (...) {
    result.error = "本地大模型看图结果解析失败。你可以改用宽松模式，或换一个支持看图的模型。";
  }
  return result;
}
