#include "LanguageStore.h"

#include "AppPaths.h"

#include <algorithm>
#include <filesystem>

using nlohmann::json;

static const char* BUILTIN_CODES[] = {"zh", "en", "ja", "ko", "es", "fr", "de", "ru"};
static const int BUILTIN_COUNT = 8;

static std::string FileStem(const std::string& path) {
  return std::filesystem::path(path).stem().string();
}

static std::vector<std::string> LocaleSearchDirs() {
  std::vector<std::string> dirs;
  dirs.push_back(JoinPath(GetExeDir(), "locales"));
  dirs.push_back(JoinPath(JoinPath(GetExeDir(), ".."), "locales"));
  dirs.push_back(JoinPath(JoinPath(JoinPath(GetExeDir(), ".."), ".."), "locales"));
#ifdef LIVESUB_SOURCE_DIR
  dirs.push_back(JoinPath(LIVESUB_SOURCE_DIR, "locales"));
#endif
  dirs.push_back(JoinPath(GetAppDataDir(), "locales"));
  return dirs;
}

void LanguageStore::LoadBuiltIn() {
  packs_.clear();
  strings_.clear();
  langNames_.clear();
  packs_["zh"] = {"zh", "中文"};
  packs_["en"] = {"en", "English"};
  packs_["ja"] = {"ja", "日本語"};
  packs_["ko"] = {"ko", "한국어"};
  packs_["es"] = {"es", "Español"};
  packs_["fr"] = {"fr", "Français"};
  packs_["de"] = {"de", "Deutsch"};
  packs_["ru"] = {"ru", "Русский"};
}

void LanguageStore::LoadFile(const std::string& path) {
  try {
    json body = json::parse(ReadTextFile(path));
    std::string code = body.value("code", FileStem(path));
    if (code.empty()) {
      return;
    }
    LanguagePackInfo info;
    info.code = code;
    info.name = body.value("name", packs_.count(code) ? packs_[code].name : code);
    packs_[code] = info;
    if (body.contains("strings") && body["strings"].is_object()) {
      for (auto it = body["strings"].begin(); it != body["strings"].end(); ++it) {
        if (it.value().is_string()) {
          strings_[code][it.key()] = it.value().get<std::string>();
        }
      }
    }
    if (body.contains("langNames") && body["langNames"].is_object()) {
      for (auto it = body["langNames"].begin(); it != body["langNames"].end(); ++it) {
        if (it.value().is_string()) {
          langNames_[code][it.key()] = it.value().get<std::string>();
        }
      }
    }
  } catch (...) {
  }
}

void LanguageStore::LoadDirectory(const std::string& dir) {
  std::error_code error;
  if (!std::filesystem::exists(dir, error)) {
    return;
  }
  std::vector<std::string> files;
  for (const auto& entry : std::filesystem::directory_iterator(dir, error)) {
    if (!entry.is_regular_file()) {
      continue;
    }
    if (entry.path().extension() == ".json") {
      files.push_back(entry.path().string());
    }
  }
  std::sort(files.begin(), files.end());
  for (const auto& file : files) {
    LoadFile(file);
  }
}

std::string LanguageStore::ResolveUiLang(const std::string& uiLang) const {
  if (packs_.count(uiLang)) {
    return uiLang;
  }
  if (packs_.count("zh")) {
    return "zh";
  }
  if (!packs_.empty()) {
    return packs_.begin()->first;
  }
  return "zh";
}

void LanguageStore::Load(const std::string& uiLang) {
  LoadBuiltIn();
  for (const auto& dir : LocaleSearchDirs()) {
    LoadDirectory(dir);
  }
  uiLang_ = ResolveUiLang(uiLang);
}

void LanguageStore::SetUiLang(const std::string& uiLang) {
  uiLang_ = ResolveUiLang(uiLang);
}

const std::string& LanguageStore::UiLang() const {
  return uiLang_;
}

std::string LanguageStore::Text(const std::string& key) const {
  auto current = strings_.find(uiLang_);
  if (current != strings_.end()) {
    auto found = current->second.find(key);
    if (found != current->second.end() && !found->second.empty()) {
      return found->second;
    }
  }
  auto fallback = strings_.find("zh");
  if (fallback != strings_.end()) {
    auto found = fallback->second.find(key);
    if (found != fallback->second.end() && !found->second.empty()) {
      return found->second;
    }
  }
  auto english = strings_.find("en");
  if (english != strings_.end()) {
    auto found = english->second.find(key);
    if (found != english->second.end() && !found->second.empty()) {
      return found->second;
    }
  }
  return key;
}

std::string LanguageStore::LangName(const std::string& code) const {
  auto current = langNames_.find(uiLang_);
  if (current != langNames_.end()) {
    auto found = current->second.find(code);
    if (found != current->second.end() && !found->second.empty()) {
      return found->second;
    }
  }
  if (code == "auto") {
    return Text("langAuto");
  }
  auto pack = packs_.find(code);
  if (pack != packs_.end()) {
    return pack->second.name;
  }
  return code;
}

std::vector<LanguagePackInfo> LanguageStore::ListPacks() const {
  std::vector<LanguagePackInfo> list;
  std::map<std::string, bool> seen;
  for (int index = 0; index < BUILTIN_COUNT; ++index) {
    auto found = packs_.find(BUILTIN_CODES[index]);
    if (found != packs_.end()) {
      list.push_back(found->second);
      seen[found->first] = true;
    }
  }
  for (const auto& item : packs_) {
    if (!seen[item.first]) {
      list.push_back(item.second);
    }
  }
  return list;
}

std::vector<std::string> LanguageStore::TargetCodes() const {
  std::vector<std::string> codes;
  for (const auto& pack : ListPacks()) {
    codes.push_back(pack.code);
  }
  return codes;
}

std::vector<std::string> LanguageStore::SourceCodes() const {
  std::vector<std::string> codes = {"auto"};
  for (const auto& code : TargetCodes()) {
    codes.push_back(code);
  }
  return codes;
}

nlohmann::json LanguageStore::ToPublicJson() const {
  json packs = json::array();
  for (const auto& pack : ListPacks()) {
    packs.push_back({{"code", pack.code}, {"name", pack.name}});
  }
  json strings = json::object();
  auto current = strings_.find(uiLang_);
  if (current != strings_.end()) {
    for (const auto& item : current->second) {
      strings[item.first] = item.second;
    }
  }
  json names = json::object();
  for (const auto& pack : ListPacks()) {
    names[pack.code] = LangName(pack.code);
  }
  names["auto"] = LangName("auto");
  return {
      {"uiLang", uiLang_},
      {"packs", packs},
      {"strings", strings},
      {"langNames", names},
      {"targetCodes", TargetCodes()},
      {"sourceCodes", SourceCodes()},
  };
}

bool LanguageStore::HasPack(const std::string& code) const {
  return packs_.count(code) > 0;
}

LanguageStore& SharedLanguages() {
  static LanguageStore store;
  return store;
}

void LoadSharedLanguages(const std::string& uiLang) {
  SharedLanguages().Load(uiLang);
}
