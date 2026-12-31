#include "LocalServer.h"

#include "JsonUtil.h"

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

LocalServer::LocalServer(
    SettingsStore& settings,
    KeyStore& keys,
    CacheStore& cache,
    Engine& engine,
    ProviderHub& providers,
    std::string token)
    : settings_(settings),
      keys_(keys),
      cache_(cache),
      engine_(engine),
      providers_(providers),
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

    server->Get("/v1/bootstrap", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        response.status = 401;
        response.set_content("{\"error\":\"unauthorized\"}", "application/json");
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
      json body = {
          {"settings", settings_.ToPublicJson()},
          {"providers", providers},
          {"cacheCount", cache_.CountCues()},
      };
      response.set_content(body.dump(), "application/json");
    });

    server->Post("/v1/settings", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        response.status = 401;
        return;
      }
      try {
        settings_.ApplyPublicJson(json::parse(request.body));
        settings_.Save();
        response.set_content(settings_.ToPublicJson().dump(), "application/json");
      } catch (...) {
        response.status = 400;
        response.set_content("{\"error\":\"invalid settings\"}", "application/json");
      }
    });

    server->Post("/v1/video/chunk", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        response.status = 401;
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
            {"cues", cues},
            {"settings", settings_.ToPublicJson()},
        };
        response.set_content(out.dump(), "application/json");
      } catch (...) {
        response.status = 400;
        response.set_content("{\"error\":\"invalid video chunk\"}", "application/json");
      }
    });

    server->Post("/v1/manga/page", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        response.status = 401;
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
        response.status = 400;
        response.set_content("{\"error\":\"invalid manga page\"}", "application/json");
      }
    });

    server->Post("/v1/translate", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        response.status = 401;
        return;
      }
      try {
        json body = json::parse(request.body);
        auto cue = engine_.TranslateText(body.value("text", ""), body.value("sourceLang", "auto"));
        response.set_content(CueToJson(cue).dump(), "application/json");
      } catch (...) {
        response.status = 400;
      }
    });

    server->Post("/v1/cache/clear", [this](const httplib::Request& request, httplib::Response& response) {
      if (!CheckToken(request, token_)) {
        response.status = 401;
        return;
      }
      cache_.ClearAll();
      response.set_content("{\"ok\":true}", "application/json");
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
