#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct SubtitleCue {
  int64_t startMs = 0;
  int64_t endMs = 0;
  std::string sourceText;
  std::string translatedText;
  std::string sourceLang;
  std::string targetLang;
  bool corrected = false;
  bool fromCache = false;
};

struct MangaBlock {
  double x = 0;
  double y = 0;
  double w = 0;
  double h = 0;
  std::string sourceText;
  std::string translatedText;
};

struct MangaPageResult {
  std::string pageKey;
  std::string sourceLang;
  std::string targetLang;
  std::vector<MangaBlock> blocks;
  bool fromCache = false;
  std::string notice;
  std::string traceId;
  std::string errorCode;
  std::string action;
};

struct ProviderInfo {
  std::string id;
  std::string displayName;
  std::string costLevel;
  std::string notes;
  bool supportsAsr = false;
  bool supportsTranslate = false;
  bool supportsVision = false;
};

struct EngineNotice {
  std::string level;
  std::string message;
};
