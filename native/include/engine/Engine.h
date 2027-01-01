#pragma once

#include "CacheStore.h"
#include "OpenModePipeline.h"
#include "Providers.h"
#include "SettingsStore.h"
#include "TraceLog.h"
#include "Types.h"

#include <mutex>
#include <string>
#include <vector>

struct VideoChunkRequest {
  std::string mediaKey;
  std::string mediaUrl;
  std::vector<unsigned char> wavBytes;
  int64_t startMs = 0;
  int64_t endMs = 0;
  bool preferCache = true;
  bool forceRefresh = false;
};

struct VideoChunkResponse {
  bool ok = false;
  bool cacheHit = false;
  bool usedLocalFallback = false;
  std::string notice;
  std::string traceId;
  std::string errorCode;
  std::string action;
  std::vector<SubtitleCue> cues;
};

struct MangaRequest {
  std::string mediaKey;
  std::string pageKey;
  std::vector<unsigned char> imageBytes;
  std::string mimeType;
  bool preferCache = true;
  bool forceRefresh = false;
};

class Engine {
 public:
  Engine(SettingsStore& settings, KeyStore& keys, CacheStore& cache, ProviderHub& providers, TraceLog& traceLog);
  VideoChunkResponse ProcessVideoChunk(const VideoChunkRequest& request);
  VideoChunkResponse TranslateCaptions(
      const std::string& mediaKey,
      const std::vector<SubtitleCue>& cues,
      const std::string& sourceLang);
  VideoChunkResponse LoadTimedCues(const std::string& mediaKey, int64_t startMs, int64_t endMs);
  MangaPageResult ProcessMangaPage(const MangaRequest& request);
  SubtitleCue TranslateText(const std::string& text, const std::string& sourceLang);
  std::vector<SubtitleCue> TranslateBatch(const std::vector<std::string>& texts, const std::string& sourceLang);
  std::string LastNotice() const;
  std::string LastTraceId() const;
  bool LastOk() const;

 private:
  SettingsStore& settings_;
  KeyStore& keys_;
  CacheStore& cache_;
  ProviderHub& providers_;
  TraceLog& traceLog_;
  OpenModePipeline openMode_;
  mutable std::mutex mutex_;
  std::string lastNotice_;
  std::string lastTraceId_;
  bool lastOk_ = false;

  bool CacheOn() const;
  ProviderResult RunAsr(const AsrRequest& request, bool& usedLocal);
  ProviderResult RunTranslate(const TranslateRequest& request, bool& usedLocal);
  ProviderResult RunManga(const VisionRequest& request, bool& usedLocal);
};
