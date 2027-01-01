#include "Engine.h"

#include "JsonUtil.h"
#include "LanguageStore.h"

#include <chrono>

static std::string UiText(const char* key) {
  return SharedLanguages().Text(key);
}

static int ElapsedMs(const std::chrono::steady_clock::time_point& started) {
  return static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(
                              std::chrono::steady_clock::now() - started)
                              .count());
}

Engine::Engine(SettingsStore& settings, KeyStore& keys, CacheStore& cache, ProviderHub& providers, TraceLog& traceLog)
    : settings_(settings), keys_(keys), cache_(cache), providers_(providers), traceLog_(traceLog) {}

bool Engine::CacheOn() const { return settings_.Get().cacheEnabled == 1; }

std::string Engine::LastNotice() const { return lastNotice_; }

std::string Engine::LastTraceId() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return lastTraceId_;
}

bool Engine::LastOk() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return lastOk_;
}

ProviderResult Engine::RunAsr(const AsrRequest& request, bool& usedLocal) {
  usedLocal = false;
  const auto& settings = settings_.Get();
  if (request.wavBytes.empty()) {
    ProviderResult empty;
    empty.error = UiText("noticeEmptyAudio");
    lastNotice_ = empty.error;
    return empty;
  }
  std::string provider = settings.asrProvider;
  if (provider == "gemini" && !keys_.HasKey("gemini") && keys_.HasKey("deepseek")) {
    provider = "deepseek";
  }
  if (provider != "demo" && provider != "local" && !keys_.HasKey(provider)) {
    if (keys_.HasKey("deepseek")) {
      provider = "deepseek";
    } else {
      provider = "demo";
      lastNotice_ = UiText("noticeAsrKeyMissing");
    }
  }
  auto result = providers_.Transcribe(provider, request);
  if (!result.ok && settings.localFallback) {
    auto local = providers_.Transcribe("local", request);
    if (local.ok) {
      usedLocal = true;
      lastNotice_ = UiText("noticeAsrFallbackLocal");
      return local;
    }
    if (provider == "demo" || !keys_.HasKey(provider)) {
      auto demo = providers_.Transcribe("demo", request);
      lastNotice_ = UiText("noticeAsrFallbackDemo");
      return demo;
    }
    lastNotice_ = result.error.empty()
                      ? UiText("noticeAsrFailed")
                      : (UiText("noticeAsrFailedReason") + result.error);
    return result;
  }
  return result;
}

ProviderResult Engine::RunTranslate(const TranslateRequest& request, bool& usedLocal) {
  usedLocal = false;
  const auto& settings = settings_.Get();
  if (settings.openMode) {
    auto result = openMode_.Translate(request, settings.openDict);
    lastNotice_ = result.ok ? UiText("noticeOpenTranslateOk")
                            : UiText("noticeOpenTranslateFail");
    usedLocal = true;
    return result;
  }
  std::string provider = settings.translateProvider;
  if (provider != "demo" && provider != "local" && provider != "custom" && !keys_.HasKey(provider)) {
    provider = "demo";
    lastNotice_ = UiText("noticeTranslateKeyMissing");
  }
  auto result = providers_.Translate(provider, request);
  if (!result.ok && settings.localFallback) {
    auto local = providers_.Translate("local", request);
    usedLocal = true;
    lastNotice_ = UiText("noticeTranslateUnavailable");
    return local;
  }
  return result;
}

ProviderResult Engine::RunManga(const VisionRequest& request, bool& usedLocal) {
  usedLocal = false;
  const auto& settings = settings_.Get();
  if (settings.openMode) {
    auto result = openMode_.ReadManga(request, settings.openDict);
    lastNotice_ = result.ok ? UiText("noticeOpenMangaOk")
                            : (result.error.empty() ? UiText("noticeOpenMangaFail")
                                                    : result.error);
    usedLocal = true;
    return result;
  }
  std::string provider = settings.mangaProvider;
  if (provider != "demo" && provider != "local" && provider != "custom" && !keys_.HasKey(provider)) {
    provider = "demo";
    lastNotice_ = UiText("noticeMangaKeyMissing");
  }
  if (request.imageBytes.empty()) {
    ProviderResult empty;
    empty.error = UiText("noticeEmptyImage");
    lastNotice_ = empty.error;
    return empty;
  }
  auto result = providers_.ReadManga(provider, request);
  if (!result.ok && settings.localFallback) {
    auto local = providers_.ReadManga("local", request);
    if (local.ok) {
      usedLocal = true;
      lastNotice_ = UiText("noticeMangaFallback");
      return local;
    }
    lastNotice_ = UiText("noticeMangaFallbackFailed");
    return result;
  }
  return result;
}

VideoChunkResponse Engine::ProcessVideoChunk(const VideoChunkRequest& request) {
  std::lock_guard<std::mutex> lock(mutex_);
  VideoChunkResponse response;
  lastNotice_.clear();
  auto started = std::chrono::steady_clock::now();
  response.traceId = traceLog_.NewTraceId();
  traceLog_.Write("info", response.traceId, "run", "start", 0, UiText("noticeVideoStart"));
  const auto& settings = settings_.Get();
  std::string mediaKey = request.mediaKey.empty() ? MakeMediaKey(request.mediaUrl) : request.mediaKey;
  if (settings.openMode) {
    mediaKey += "|open";
  }

  if (CacheOn() && request.preferCache && !request.forceRefresh) {
    auto cached = cache_.LoadVideoCues(mediaKey, settings.targetLang, request.startMs, request.endMs);
    if (!cached.empty()) {
      response.ok = true;
      response.cacheHit = true;
      response.cues = cached;
      response.notice = UiText("noticeCacheHit");
      traceLog_.Write("info", response.traceId, "cache", "hit", ElapsedMs(started), response.notice);
      return response;
    }
    auto sourceCached = cache_.LoadVideoSourceCues(mediaKey, request.startMs, request.endMs);
    if (!sourceCached.empty()) {
      for (auto cue : sourceCached) {
        if (cue.targetLang != settings.targetLang) {
          bool usedLocal = false;
          TranslateRequest translateRequest{cue.sourceText, cue.sourceLang, settings.targetLang};
          auto translated = RunTranslate(translateRequest, usedLocal);
          cue.translatedText = translated.ok ? translated.text : cue.sourceText;
          cue.targetLang = settings.targetLang;
          cue.fromCache = true;
          if (CacheOn()) {
            cache_.SaveVideoCue(mediaKey, cue);
          }
        }
        response.cues.push_back(cue);
      }
      response.ok = true;
      response.cacheHit = true;
      response.notice = UiText("noticeCacheReuse");
      traceLog_.Write("info", response.traceId, "cache", "reuse-source", ElapsedMs(started), response.notice);
      return response;
    }
  }

  AsrRequest asr;
  asr.wavBytes = request.wavBytes;
  asr.sourceLang = settings.sourceLang;
  asr.startMs = request.startMs;
  asr.endMs = request.endMs;
  bool usedLocalAsr = false;
  auto asrResult = RunAsr(asr, usedLocalAsr);
  if (!asrResult.ok || asrResult.text.empty()) {
    response.notice = lastNotice_.empty()
                          ? "没有识别到有效人声。当前没有生成字幕，你可以继续播放，或检查音频是否正常。"
                          : lastNotice_;
    response.errorCode = "INVALID_INPUT";
    response.action = "继续播放，或检查当前页面是否有声音。";
    traceLog_.Write("warn", response.traceId, "asr", "empty", ElapsedMs(started), response.notice);
    return response;
  }
  if (!lastNotice_.empty()) {
    traceLog_.Write("warn", response.traceId, "asr", "fallback", ElapsedMs(started), lastNotice_);
  } else {
    traceLog_.Write("info", response.traceId, "asr", "ok", ElapsedMs(started), "已完成语音识别。");
  }

  std::string sourceLang = settings.sourceLang == "auto" ? DetectLangHint(asrResult.text) : settings.sourceLang;
  bool usedLocalMt = false;
  TranslateRequest translateRequest{asrResult.text, sourceLang, settings.targetLang};
  auto translated = RunTranslate(translateRequest, usedLocalMt);

  SubtitleCue cue;
  cue.startMs = request.startMs;
  cue.endMs = request.endMs;
  cue.sourceText = asrResult.text;
  cue.translatedText = translated.ok ? translated.text : asrResult.text;
  cue.sourceLang = sourceLang;
  cue.targetLang = settings.targetLang;
  cue.corrected = settings.timingMode != "fast";
  if (CacheOn()) {
    cache_.SaveVideoCue(mediaKey, cue);
  }
  response.ok = true;
  response.usedLocalFallback = usedLocalAsr || usedLocalMt;
  response.cues.push_back(cue);
  response.notice = lastNotice_.empty() ? "字幕已生成。" : lastNotice_;
  bool asrFallback = response.notice.find("演示") != std::string::npos || response.notice.find("本地") != std::string::npos;
  traceLog_.Write((response.usedLocalFallback || asrFallback) ? "warn" : "info", response.traceId, "translate", "ok", ElapsedMs(started), response.notice);
  lastTraceId_ = response.traceId;
  lastOk_ = response.ok;
  return response;
}

MangaPageResult Engine::ProcessMangaPage(const MangaRequest& request) {
  std::lock_guard<std::mutex> lock(mutex_);
  MangaPageResult page;
  lastNotice_.clear();
  auto started = std::chrono::steady_clock::now();
  page.traceId = traceLog_.NewTraceId();
  traceLog_.Write("info", page.traceId, "run", "start", 0, "开始处理漫画页面请求。");
  const auto& settings = settings_.Get();
  page.pageKey = request.pageKey;
  page.targetLang = settings.targetLang;
  std::string mediaKey = request.mediaKey;
  if (settings.openMode) {
    mediaKey += "|open";
  }

  if (CacheOn() && request.preferCache && !request.forceRefresh) {
    if (cache_.LoadMangaPage(mediaKey, request.pageKey, settings.targetLang, page)) {
      page.notice = "已使用上次保存的漫画译文，这次没有重新识别。";
      traceLog_.Write("info", page.traceId, "cache", "hit", ElapsedMs(started), page.notice);
      return page;
    }
  }

  VisionRequest vision;
  vision.imageBytes = request.imageBytes;
  vision.mimeType = request.mimeType.empty() ? "image/png" : request.mimeType;
  vision.sourceLang = settings.sourceLang;
  vision.targetLang = settings.targetLang;
  bool usedLocal = false;
  auto result = RunManga(vision, usedLocal);
  page.blocks = result.blocks;
  page.sourceLang = settings.sourceLang;
  if (result.ok) {
    page.notice = lastNotice_.empty() ? "漫画译文已生成。" : lastNotice_;
    traceLog_.Write("info", page.traceId, "manga", "ok", ElapsedMs(started), page.notice);
  } else {
    page.notice = lastNotice_.empty() ? "漫画识别没有成功。当前没有生成译文，你可以稍后重试。" : lastNotice_;
    page.errorCode = request.imageBytes.empty() ? "INVALID_INPUT" : "PROVIDER_FAILED";
    page.action = request.imageBytes.empty() ? "滚动到清晰的漫画页后再试。" : "稍后重试，或改用其他漫画引擎。";
    traceLog_.Write("error", page.traceId, "manga", "failed", ElapsedMs(started), page.notice);
  }
  if (result.ok && CacheOn()) {
    cache_.SaveMangaPage(mediaKey, page);
  }
  return page;
}

VideoChunkResponse Engine::TranslateCaptions(
    const std::string& mediaKey,
    const std::vector<SubtitleCue>& cues,
    const std::string& sourceLang) {
  std::lock_guard<std::mutex> lock(mutex_);
  VideoChunkResponse response;
  lastNotice_.clear();
  auto started = std::chrono::steady_clock::now();
  response.traceId = traceLog_.NewTraceId();
  traceLog_.Write("info", response.traceId, "run", "start", 0, "开始处理视频字幕轨。");
  const auto& settings = settings_.Get();
  std::string cacheKey = mediaKey;
  if (settings.openMode) {
    cacheKey += "|open";
  }
  std::string resolvedSource = sourceLang.empty() ? settings.sourceLang : sourceLang;
  for (auto cue : cues) {
    if (cue.sourceText.empty()) {
      continue;
    }
    if (CacheOn()) {
      auto cached = cache_.LoadVideoCues(cacheKey, settings.targetLang, cue.startMs, cue.endMs);
      bool reused = false;
      for (const auto& item : cached) {
        if (item.startMs == cue.startMs && item.endMs == cue.endMs && item.sourceText == cue.sourceText) {
          response.cues.push_back(item);
          reused = true;
          break;
        }
      }
      if (reused) {
        continue;
      }
    }
    bool usedLocal = false;
    TranslateRequest request{cue.sourceText, resolvedSource == "auto" ? DetectLangHint(cue.sourceText) : resolvedSource, settings.targetLang};
    auto translated = RunTranslate(request, usedLocal);
    cue.translatedText = translated.ok ? translated.text : cue.sourceText;
    cue.sourceLang = request.sourceLang;
    cue.targetLang = settings.targetLang;
    cue.corrected = false;
    if (CacheOn()) {
      cache_.SaveVideoCue(cacheKey, cue);
    }
    response.cues.push_back(cue);
    response.usedLocalFallback = response.usedLocalFallback || usedLocal;
  }
  response.ok = !response.cues.empty();
  response.notice = response.ok ? UiText("noticeCaptionOk") : UiText("noticeCaptionEmpty");
  traceLog_.Write(response.ok ? "info" : "warn", response.traceId, "caption", response.ok ? "ok" : "empty", ElapsedMs(started), response.notice);
  return response;
}

VideoChunkResponse Engine::LoadTimedCues(const std::string& mediaKey, int64_t startMs, int64_t endMs) {
  std::lock_guard<std::mutex> lock(mutex_);
  VideoChunkResponse response;
  auto started = std::chrono::steady_clock::now();
  response.traceId = traceLog_.NewTraceId();
  const auto& settings = settings_.Get();
  std::string cacheKey = mediaKey;
  if (settings.openMode) {
    cacheKey += "|open";
  }
  response.cues = cache_.LoadVideoCues(cacheKey, settings.targetLang, startMs, endMs);
  response.ok = !response.cues.empty();
  response.cacheHit = response.ok;
  response.notice = response.ok ? UiText("noticeTimedOk") : UiText("noticeTimedEmpty");
  traceLog_.Write(response.ok ? "info" : "warn", response.traceId, "cache", response.ok ? "timed" : "empty", ElapsedMs(started), response.notice);
  lastTraceId_ = response.traceId;
  lastOk_ = response.ok;
  return response;
}

std::vector<SubtitleCue> Engine::TranslateBatch(const std::vector<std::string>& texts, const std::string& sourceLang) {
  const auto& settings = settings_.Get();
  if (settings.openMode) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> unique;
    std::vector<size_t> indexes;
    for (const auto& text : texts) {
      size_t found = unique.size();
      for (size_t index = 0; index < unique.size(); ++index) {
        if (unique[index] == text) {
          found = index;
          break;
        }
      }
      if (found == unique.size()) {
        unique.push_back(text);
      }
      indexes.push_back(found);
    }
    auto translated = openMode_.TranslateBatch(unique, sourceLang, settings.targetLang, settings.openDict);
    std::vector<SubtitleCue> cues;
    for (size_t index = 0; index < texts.size(); ++index) {
      SubtitleCue cue;
      cue.sourceText = texts[index];
      size_t uniqueIndex = indexes[index];
      cue.translatedText = uniqueIndex < translated.size() ? translated[uniqueIndex] : texts[index];
      cue.sourceLang = sourceLang;
      cue.targetLang = settings.targetLang;
      cues.push_back(cue);
    }
    return cues;
  }
  std::vector<SubtitleCue> cues;
  for (const auto& text : texts) {
    cues.push_back(TranslateText(text, sourceLang));
  }
  return cues;
}

SubtitleCue Engine::TranslateText(const std::string& text, const std::string& sourceLang) {
  std::lock_guard<std::mutex> lock(mutex_);
  lastNotice_.clear();
  auto started = std::chrono::steady_clock::now();
  std::string traceId = traceLog_.NewTraceId();
  lastTraceId_ = traceId;
  traceLog_.Write("info", traceId, "run", "start", 0, UiText("noticeTranslateStart"));
  const auto& settings = settings_.Get();
  bool usedLocal = false;
  TranslateRequest request{text, sourceLang, settings.targetLang};
  auto translated = RunTranslate(request, usedLocal);
  SubtitleCue cue;
  cue.sourceText = text;
  cue.translatedText = translated.ok ? translated.text : text;
  cue.sourceLang = sourceLang;
  cue.targetLang = settings.targetLang;
  lastOk_ = translated.ok;
  traceLog_.Write(
      translated.ok ? (lastNotice_.empty() ? "info" : "warn") : "error",
      traceId,
      "translate",
      translated.ok ? "ok" : "failed",
      ElapsedMs(started),
      translated.ok ? (lastNotice_.empty() ? UiText("noticeTranslateDone") : lastNotice_)
                    : UiText("noticeTranslateUnavailable"));
  return cue;
}
