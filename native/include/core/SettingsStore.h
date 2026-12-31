#pragma once

#include <string>
#include <nlohmann/json.hpp>

struct OverlayStyle {
  int fontSize = 28;
  std::string fontColor = "#FFFFFF";
  std::string outlineColor = "#000000";
  std::string backgroundColor = "rgba(0,0,0,0.0)";
  double backgroundOpacity = 0.0;
  int bottomOffset = 48;
  std::string position = "bottom";
};

struct AppSettings {
  int listenPort = 17890;
  std::string sourceLang = "auto";
  std::string targetLang = "zh";
  std::string uiLang = "zh";
  std::string asrProvider = "deepseek";
  std::string translateProvider = "deepseek";
  std::string mangaProvider = "deepseek";
  bool localFallback = true;
  bool openMode = false;
  bool openDict = true;
  std::string localLlmUrl = "http://127.0.0.1:11434/v1/chat/completions";
  std::string localLlmModel;
  std::string customUrl = "https://api.openai.com/v1/chat/completions";
  std::string customModel;
  std::string awsRegion = "us-east-1";
  nlohmann::json providerModels = nlohmann::json::object();
  std::string timingMode = "fast";
  std::string subtitleMode = "translation";
  int cacheEnabled = -1;
  bool cacheAskOnHit = true;
  bool bilingualToggle = true;
  int maxLines = 2;
  OverlayStyle overlay;
};

class SettingsStore {
 public:
  explicit SettingsStore(std::string filePath);
  bool Load();
  bool Save() const;
  AppSettings& Get();
  const AppSettings& Get() const;
  nlohmann::json ToPublicJson() const;
  void ApplyPublicJson(const nlohmann::json& body);

 private:
  std::string filePath_;
  AppSettings settings_;
};
