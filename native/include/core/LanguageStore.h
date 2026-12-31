#pragma once

#include <nlohmann/json.hpp>
#include <map>
#include <string>
#include <vector>

struct LanguagePackInfo {
  std::string code;
  std::string name;
};

class LanguageStore {
 public:
  void Load(const std::string& uiLang);
  void SetUiLang(const std::string& uiLang);
  const std::string& UiLang() const;
  std::string Text(const std::string& key) const;
  std::string LangName(const std::string& code) const;
  std::vector<LanguagePackInfo> ListPacks() const;
  std::vector<std::string> TargetCodes() const;
  std::vector<std::string> SourceCodes() const;
  nlohmann::json ToPublicJson() const;
  bool HasPack(const std::string& code) const;

 private:
  void LoadBuiltIn();
  void LoadDirectory(const std::string& dir);
  void LoadFile(const std::string& path);
  std::string ResolveUiLang(const std::string& uiLang) const;

  std::string uiLang_ = "zh";
  std::map<std::string, LanguagePackInfo> packs_;
  std::map<std::string, std::map<std::string, std::string>> strings_;
  std::map<std::string, std::map<std::string, std::string>> langNames_;
};

LanguageStore& SharedLanguages();
void LoadSharedLanguages(const std::string& uiLang);
