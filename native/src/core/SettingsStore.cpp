#include "SettingsStore.h"

#include "AppPaths.h"

using nlohmann::json;

SettingsStore::SettingsStore(std::string filePath) : filePath_(std::move(filePath)) {}

bool SettingsStore::Load() {
  if (!FileExists(filePath_)) {
    return Save();
  }
  try {
    json body = json::parse(ReadTextFile(filePath_));
    ApplyPublicJson(body);
    return true;
  } catch (...) {
    return false;
  }
}

bool SettingsStore::Save() const {
  json body = ToPublicJson();
  body["listenPort"] = settings_.listenPort;
  return WriteTextFile(filePath_, body.dump(2));
}

AppSettings& SettingsStore::Get() { return settings_; }
const AppSettings& SettingsStore::Get() const { return settings_; }

json SettingsStore::ToPublicJson() const {
  return {
      {"listenPort", settings_.listenPort},
      {"sourceLang", settings_.sourceLang},
      {"targetLang", settings_.targetLang},
      {"uiLang", settings_.uiLang},
      {"asrProvider", settings_.asrProvider},
      {"translateProvider", settings_.translateProvider},
      {"mangaProvider", settings_.mangaProvider},
      {"localFallback", settings_.localFallback},
      {"openMode", settings_.openMode},
      {"openDict", settings_.openDict},
      {"localLlmUrl", settings_.localLlmUrl},
      {"localLlmModel", settings_.localLlmModel},
      {"customUrl", settings_.customUrl},
      {"customModel", settings_.customModel},
      {"awsRegion", settings_.awsRegion},
      {"providerModels", settings_.providerModels},
      {"timingMode", settings_.timingMode},
      {"subtitleMode", settings_.subtitleMode},
      {"cacheEnabled", settings_.cacheEnabled},
      {"cacheAskOnHit", settings_.cacheAskOnHit},
      {"bilingualToggle", settings_.bilingualToggle},
      {"maxLines", settings_.maxLines},
      {"overlay",
       {{"fontSize", settings_.overlay.fontSize},
        {"fontColor", settings_.overlay.fontColor},
        {"outlineColor", settings_.overlay.outlineColor},
        {"backgroundColor", settings_.overlay.backgroundColor},
        {"backgroundOpacity", settings_.overlay.backgroundOpacity},
        {"bottomOffset", settings_.overlay.bottomOffset},
        {"position", settings_.overlay.position}}},
  };
}

void SettingsStore::ApplyPublicJson(const json& body) {
  settings_.listenPort = body.value("listenPort", settings_.listenPort);
  settings_.sourceLang = body.value("sourceLang", settings_.sourceLang);
  settings_.targetLang = body.value("targetLang", settings_.targetLang);
  settings_.uiLang = body.value("uiLang", settings_.uiLang);
  settings_.asrProvider = body.value("asrProvider", settings_.asrProvider);
  settings_.translateProvider = body.value("translateProvider", settings_.translateProvider);
  settings_.mangaProvider = body.value("mangaProvider", settings_.mangaProvider);
  settings_.localFallback = body.value("localFallback", settings_.localFallback);
  settings_.openMode = body.value("openMode", settings_.openMode);
  settings_.openDict = body.value("openDict", settings_.openDict);
  settings_.localLlmUrl = body.value("localLlmUrl", settings_.localLlmUrl);
  settings_.localLlmModel = body.value("localLlmModel", settings_.localLlmModel);
  settings_.customUrl = body.value("customUrl", settings_.customUrl);
  settings_.customModel = body.value("customModel", settings_.customModel);
  settings_.awsRegion = body.value("awsRegion", settings_.awsRegion);
  if (body.contains("providerModels") && body["providerModels"].is_object()) {
    settings_.providerModels = body["providerModels"];
  }
  settings_.timingMode = body.value("timingMode", settings_.timingMode);
  settings_.subtitleMode = body.value("subtitleMode", settings_.subtitleMode);
  settings_.cacheEnabled = body.value("cacheEnabled", settings_.cacheEnabled);
  settings_.cacheAskOnHit = body.value("cacheAskOnHit", settings_.cacheAskOnHit);
  settings_.bilingualToggle = body.value("bilingualToggle", settings_.bilingualToggle);
  settings_.maxLines = body.value("maxLines", settings_.maxLines);
  if (body.contains("overlay") && body["overlay"].is_object()) {
    const auto& overlay = body["overlay"];
    settings_.overlay.fontSize = overlay.value("fontSize", settings_.overlay.fontSize);
    settings_.overlay.fontColor = overlay.value("fontColor", settings_.overlay.fontColor);
    settings_.overlay.outlineColor = overlay.value("outlineColor", settings_.overlay.outlineColor);
    settings_.overlay.backgroundColor = overlay.value("backgroundColor", settings_.overlay.backgroundColor);
    settings_.overlay.backgroundOpacity = overlay.value("backgroundOpacity", settings_.overlay.backgroundOpacity);
    settings_.overlay.bottomOffset = overlay.value("bottomOffset", settings_.overlay.bottomOffset);
    settings_.overlay.position = overlay.value("position", settings_.overlay.position);
  }
}
