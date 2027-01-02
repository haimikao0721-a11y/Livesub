#include "LocalServer.h"

#include "JsonUtil.h"
#include "LanguageStore.h"

#include <httplib.h>
#include <nlohmann/json.hpp>

using nlohmann::json;

static bool CheckToken(const httplib::Request& request, const std::string& token) {
  auto header = request.get_header_value("X-LiveSub-Token");
  if (header == token) {
    return true;
  }
  if (request.has_param("token") && request.get_param_value("token") == token) {
    return true;
  }
  return false;
}

static void WriteUnauthorized(TraceLog& traceLog, httplib::Response& response) {
  std::string traceId = traceLog.NewTraceId();
  json body = {
      {"ok", false},
      {"traceId", traceId},
      {"errorCode", "UNAUTHORIZED"},
      {"notice", SharedLanguages().Text("noticeUnauthorized")},
      {"action", SharedLanguages().Text("noticeUnauthorizedAction")},
  };
  traceLog.Write("error", traceId, "auth", "unauthorized", 0, body["notice"]);
  response.status = 401;
  response.set_content(body.dump(), "application/json");
}

LocalServer::LocalServer(
    SettingsStore& settings,
    KeyStore& keys,
    CacheStore& cache,
    Engine& engine,
    ProviderHub& providers,
    TraceLog& traceLog,
    std::string token)
    : settings_(settings),
      keys_(keys),
      cache_(cache),
      engine_(engine),
      providers_(providers),
      traceLog_(traceLog),
      token_(std::move(token)) {}

LocalServer::~LocalServer() { Stop(); }

int LocalServer::Port() const { return settings_.Get().listenPort; }
const std::string& LocalServer::Token() const { return token_; }

bool LocalServer::Start() {
  if (running_) {
    return true;
  }
  running_ = true;
  worker_ = std::thread([this]() {
    auto* server = new httplib::Server();
    server_ = server;
    server->set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Headers", "Content-Type, X-LiveSub-Token"},
        {"Access-Control-Allow-Methods", "GET, POST, OPTIONS"},
    });
    server->Options(".*", [](const httplib::Request&, httplib::Response& response) {
      response.status = 204;
    });

    server->Get("/health", [this](const httplib::Request&, httplib::Response& response) {
      json body = {{"ok", true}, {"name", "LiveSub"}, {"port", Port()}};
      response.set_content(body.dump(), "application/json");
    });

    server->Get("/v1/languages", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      SharedLanguages().Load(settings_.Get().uiLang);
      response.set_content(SharedLanguages().ToPublicJson().dump(), "application/json");
    });

    server->Get("/v1/bootstrap", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      json providers = json::array();
      for (const auto& item : providers_.ListProviders()) {
        providers.push_back({
            {"id", item.id},
            {"displayName", item.displayName},
            {"costLevel", item.costLevel},
            {"notes", item.notes},
            {"supportsAsr", item.supportsAsr},
            {"supportsTranslate", item.supportsTranslate},
            {"supportsVision", item.supportsVision},
            {"hasKey", keys_.HasKey(item.id)},
        });
      }
      bool localAvailable = providers_.LocalLlmAvailable();
      SharedLanguages().SetUiLang(settings_.Get().uiLang);
      json body = {
          {"settings", settings_.ToPublicJson()},
          {"providers", providers},
          {"cacheCount", cache_.CountCues()},
          {"languages", SharedLanguages().ToPublicJson()},
          {"localLlm",
           {{"available", localAvailable},
            {"url", settings_.Get().localLlmUrl},
            {"model", localAvailable ? providers_.LocalLlmModel() : settings_.Get().localLlmModel}}},
      };
      response.set_content(body.dump(), "application/json");
    });

    server->Post("/v1/settings", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      try {
        settings_.ApplyPublicJson(json::parse(request.body));
        settings_.Save();
        LoadSharedLanguages(settings_.Get().uiLang);
        response.set_content(settings_.ToPublicJson().dump(), "application/json");
      } catch (...) {
        std::string traceId = traceLog_.NewTraceId();
        json body = {
            {"ok", false},
            {"traceId", traceId},
            {"errorCode", "INVALID_INPUT"},
            {"notice", "这次设置内容无法保存。当前设置没有改变，你可以检查后再提交。"},
            {"action", "重新打开设置后再保存。"},
        };
        traceLog_.Write("error", traceId, "settings", "invalid", 0, body["notice"]);
        response.status = 400;
        response.set_content(body.dump(), "application/json");
      }
    });

    server->Post("/v1/video/chunk", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      try {
        json body = json::parse(request.body);
        VideoChunkRequest chunk;
        chunk.mediaUrl = body.value("mediaUrl", "");
        chunk.mediaKey = body.value("mediaKey", MakeMediaKey(chunk.mediaUrl));
        chunk.startMs = body.value("startMs", 0);
        chunk.endMs = body.value("endMs", 0);
        chunk.preferCache = body.value("preferCache", true);
        chunk.forceRefresh = body.value("forceRefresh", false);
        chunk.wavBytes = Base64Decode(body.value("wavBase64", ""));
        auto result = engine_.ProcessVideoChunk(chunk);
        json cues = json::array();
        for (const auto& cue : result.cues) {
          cues.push_back(CueToJson(cue));
        }
        json out = {
            {"ok", result.ok},
            {"cacheHit", result.cacheHit},
            {"usedLocalFallback", result.usedLocalFallback},
            {"notice", result.notice},
            {"traceId", result.traceId},
            {"errorCode", result.errorCode},
            {"action", result.action},
            {"cues", cues},
            {"settings", settings_.ToPublicJson()},
        };
        response.set_content(out.dump(), "application/json");
      } catch (...) {
        std::string traceId = traceLog_.NewTraceId();
        json body = {
            {"ok", false},
            {"traceId", traceId},
            {"errorCode", "INVALID_INPUT"},
            {"notice", "这次视频请求内容不完整。当前没有生成字幕，你可以重新播放后再试。"},
            {"action", "重新打开页面后再开启 LiveSub。"},
        };
        traceLog_.Write("error", traceId, "video", "invalid", 0, body["notice"]);
        response.status = 400;
        response.set_content(body.dump(), "application/json");
      }
    });

    server->Post("/v1/video/captions", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      try {
        json body = json::parse(request.body);
        std::string mediaUrl = body.value("mediaUrl", "");
        std::string mediaKey = body.value("mediaKey", MakeMediaKey(mediaUrl));
        std::vector<SubtitleCue> cues;
        if (body.contains("cues") && body["cues"].is_array()) {
          for (const auto& item : body["cues"]) {
            cues.push_back(CueFromJson(item));
          }
        }
        auto result = engine_.TranslateCaptions(mediaKey, cues, body.value("sourceLang", "auto"));
        json outCues = json::array();
        for (const auto& cue : result.cues) {
          outCues.push_back(CueToJson(cue));
        }
        json out = {
            {"ok", result.ok},
            {"notice", result.notice},
            {"traceId", result.traceId},
            {"cues", outCues},
            {"settings", settings_.ToPublicJson()},
        };
        response.set_content(out.dump(), "application/json");
      } catch (...) {
        response.status = 400;
        response.set_content("{\"ok\":false,\"notice\":\"这次字幕轨请求内容不完整。当前没有生成译文，你可以稍后重试。\"}", "application/json");
      }
    });

    server->Post("/v1/video/cues", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      try {
        json body = json::parse(request.body);
        std::string mediaUrl = body.value("mediaUrl", "");
        std::string mediaKey = body.value("mediaKey", MakeMediaKey(mediaUrl));
        auto result = engine_.LoadTimedCues(mediaKey, body.value("startMs", 0), body.value("endMs", 0));
        json outCues = json::array();
        for (const auto& cue : result.cues) {
          outCues.push_back(CueToJson(cue));
        }
        json out = {
            {"ok", result.ok},
            {"cacheHit", result.cacheHit},
            {"notice", result.notice},
            {"traceId", result.traceId},
            {"cues", outCues},
            {"settings", settings_.ToPublicJson()},
        };
        response.set_content(out.dump(), "application/json");
      } catch (...) {
        response.status = 400;
        response.set_content("{\"ok\":false,\"notice\":\"这次字幕读取请求内容不完整。你可以稍后重试。\"}", "application/json");
      }
    });

    server->Post("/v1/manga/page", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      try {
        json body = json::parse(request.body);
        MangaRequest page;
        page.mediaKey = body.value("mediaKey", MakeMediaKey(body.value("mediaUrl", "")));
        page.pageKey = body.value("pageKey", "");
        page.mimeType = body.value("mimeType", "image/png");
        page.preferCache = body.value("preferCache", true);
        page.forceRefresh = body.value("forceRefresh", false);
        page.imageBytes = Base64Decode(body.value("imageBase64", ""));
        auto result = engine_.ProcessMangaPage(page);
        response.set_content(MangaToJson(result).dump(), "application/json");
      } catch (...) {
        std::string traceId = traceLog_.NewTraceId();
        json body = {
            {"ok", false},
            {"traceId", traceId},
            {"errorCode", "INVALID_INPUT"},
            {"notice", "这次漫画请求内容不完整。当前没有生成译文，你可以稍后重试。"},
            {"action", "滚动到清晰的漫画页后再试。"},
        };
        traceLog_.Write("error", traceId, "manga", "invalid", 0, body["notice"]);
        response.status = 400;
        response.set_content(body.dump(), "application/json");
      }
    });

    server->Post("/v1/translate", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      try {
        json body = json::parse(request.body);
        auto cue = engine_.TranslateText(body.value("text", ""), body.value("sourceLang", "auto"));
        json out = CueToJson(cue);
        out["ok"] = engine_.LastOk();
        out["traceId"] = engine_.LastTraceId();
        out["notice"] = engine_.LastNotice().empty() ? SharedLanguages().Text(engine_.LastOk() ? "noticeTranslateDone" : "noticeTranslateUnavailable") : engine_.LastNotice();
        response.set_content(out.dump(), "application/json");
      } catch (...) {
        std::string traceId = traceLog_.NewTraceId();
        json body = {
            {"ok", false},
            {"traceId", traceId},
            {"errorCode", "INVALID_INPUT"},
            {"notice", "这次翻译请求内容不完整。当前没有生成译文，你可以重新输入后再试。"},
            {"action", "重新输入要翻译的文本。"},
        };
        traceLog_.Write("error", traceId, "translate", "invalid", 0, body["notice"]);
        response.status = 400;
        response.set_content(body.dump(), "application/json");
      }
    });

    server->Post("/v1/translate/batch", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      try {
        json body = json::parse(request.body);
        std::vector<std::string> texts;
        if (body.contains("texts") && body["texts"].is_array()) {
          for (const auto& item : body["texts"]) {
            texts.push_back(item.get<std::string>());
          }
        }
        auto cues = engine_.TranslateBatch(texts, body.value("sourceLang", "auto"));
        json items = json::array();
        for (const auto& cue : cues) {
          items.push_back(CueToJson(cue));
        }
        json out = {{"ok", true}, {"items", items}, {"traceId", engine_.LastTraceId()}};
        response.set_content(out.dump(), "application/json");
      } catch (...) {
        std::string traceId = traceLog_.NewTraceId();
        json body = {
            {"ok", false},
            {"traceId", traceId},
            {"errorCode", "INVALID_INPUT"},
            {"notice", "这次整页翻译请求内容不完整。当前没有替换网页文字，你可以稍后重试。"},
            {"action", "回到要翻译的页面后再试。"},
        };
        traceLog_.Write("error", traceId, "translate", "invalid", 0, body["notice"]);
        response.status = 400;
        response.set_content(body.dump(), "application/json");
      }
    });

    server->Post("/v1/cache/clear", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      cache_.ClearAll();
      response.set_content("{\"ok\":true}", "application/json");
    });

    server->Get("/v1/review", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        WriteUnauthorized(traceLog_, response);
        return;
      }
      std::string traceId = request.has_param("traceId") ? request.get_param_value("traceId") : "";
      json events = json::array();
      if (!traceId.empty()) {
        for (const auto& event : traceLog_.Load(traceId)) {
          events.push_back({
              {"time", event.time},
              {"traceId", event.traceId},
              {"level", event.level},
              {"stage", event.stage},
              {"result", event.result},
              {"durationMs", event.durationMs},
              {"message", event.message},
          });
        }
      }
      json recent = json::array();
      for (const auto& id : traceLog_.RecentTraceIds(10)) {
        recent.push_back(id);
      }
      std::string notice = "已按运行编号列出这次的运行、报错和日志。";
      bool ok = !traceId.empty() && !events.empty();
      if (traceId.empty()) {
        ok = !recent.empty();
        notice = recent.empty() ? "还没有可复查的运行记录。" : "已列出最近的运行编号。你可以选一个编号查看这次的运行、报错和日志。";
      } else if (events.empty()) {
        notice = "没有找到这次运行记录。你可以换一个运行编号再查。";
      }
      json body = {
          {"ok", ok},
          {"traceId", traceId},
          {"events", events},
          {"recentTraceIds", recent},
          {"notice", notice},
      };
      response.set_content(body.dump(), "application/json");
    });

    server->listen("127.0.0.1", settings_.Get().listenPort);
    running_ = false;
  });
  return true;
}

void LocalServer::Stop() {
  if (server_) {
    static_cast<httplib::Server*>(server_)->stop();
  }
  if (worker_.joinable()) {
    worker_.join();
  }
  if (server_) {
    delete static_cast<httplib::Server*>(server_);
    server_ = nullptr;
  }
  running_ = false;
}
