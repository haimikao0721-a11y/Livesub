#include "Engine.h"

#include "JsonUtil.h"

Engine::Engine(SettingsStore& settings, KeyStore& keys, CacheStore& cache, ProviderHub& providers)
    : settings_(settings), keys_(keys), cache_(cache), providers_(providers) {}

bool Engine::CacheOn() const { return settings_.Get().cacheEnabled == 1; }

std::string Engine::LastNotice() const { return lastNotice_; }

ProviderResult Engine::RunAsr(const AsrRequest& request, bool& usedLocal) {
  usedLocal = false;
  const auto& settings = settings_.Get();
  std::string provider = settings.asrProvider;
  if (provider != "demo" && provider != "local" && !keys_.HasKey(provider) && provider != "gemini") {
    if (keys_.HasKey("deepseek")) {
      provider = "deepseek";
    } else {
      provider = "demo";
      lastNotice_ = "未配置识别密钥，已使用演示模式";
    }
  }
  if (provider == "gemini" && !keys_.HasKey("gemini") && !keys_.HasKey("deepseek")) {
    provider = "demo";
  }
  auto result = providers_.Transcribe(provider, request);
  if (!result.ok && settings.localFallback) {
    auto local = providers_.Transcribe("local", request);
    if (local.ok) {
      usedLocal = true;
      lastNotice_ = "API 识别失败，已改走本地：" + result.error;
      return local;
    }
    auto demo = providers_.Transcribe("demo", request);
    lastNotice_ = "识别失败，已回退演示模式：" + result.error;
    return demo;
  }
  return result;
}

ProviderResult Engine::RunTranslate(const TranslateRequest& request, bool& usedLocal) {
  usedLocal = false;
  const auto& settings = settings_.Get();
  std::string provider = settings.translateProvider;
  if (provider != "demo" && provider != "local" && !keys_.HasKey(provider)) {
    provider = "demo";
    lastNotice_ = "未配置翻译密钥，已使用演示模式";
  }
  auto result = providers_.Translate(provider, request);
  if (!result.ok && settings.localFallback) {
    auto local = providers_.Translate("local", request);
    usedLocal = true;
    lastNotice_ = "API 翻译失败，已改走本地：" + result.error;
    return local;
  }
  return result;
}

ProviderResult Engine::RunManga(const VisionRequest& request, bool& usedLocal) {
  usedLocal = false;
  const auto& settings = settings_.Get();
  std::string provider = settings.mangaProvider;
  if (provider != "demo" && provider != "local" && !keys_.HasKey(provider)) {
    provider = "demo";
    lastNotice_ = "未配置漫画密钥，已使用演示模式";
  }
  auto result = providers_.ReadManga(provider, request);
  if (!result.ok && settings.localFallback) {
    auto local = providers_.ReadManga("local", request);
    usedLocal = local.ok;
    lastNotice_ = "漫画 API 失败，已改走本地备用：" + result.error;
    return local;
  }
  return result;
}

VideoChunkResponse Engine::ProcessVideoChunk(const VideoChunkRequest& request) {
  std::lock_guard<std::mutex> lock(mutex_);
  VideoChunkResponse response;
  const auto& settings = settings_.Get();
  std::string mediaKey = request.mediaKey.empty() ? MakeMediaKey(request.mediaUrl) : request.mediaKey;

  if (CacheOn() && request.preferCache && !request.forceRefresh) {
    auto cached = cache_.LoadVideoCues(mediaKey, settings.targetLang, request.startMs, request.endMs);
    if (!cached.empty()) {
      response.ok = true;
      response.cacheHit = true;
      response.cues = cached;
      response.notice = "已使用缓存字幕";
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
      response.notice = "已复用识别缓存并按当前目标语言翻译";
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
    response.notice = asrResult.error.empty() ? "没有识别到有效人声" : asrResult.error;
    return response;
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
  response.notice = lastNotice_;
  return response;
}

MangaPageResult Engine::ProcessMangaPage(const MangaRequest& request) {
  std::lock_guard<std::mutex> lock(mutex_);
  MangaPageResult page;
  const auto& settings = settings_.Get();
  page.pageKey = request.pageKey;
  page.targetLang = settings.targetLang;
  std::string mediaKey = request.mediaKey;

  if (CacheOn() && request.preferCache && !request.forceRefresh) {
    if (cache_.LoadMangaPage(mediaKey, request.pageKey, settings.targetLang, page)) {
      page.notice = "已使用漫画缓存";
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
  page.notice = result.ok ? lastNotice_ : result.error;
  if (result.ok && CacheOn()) {
    cache_.SaveMangaPage(mediaKey, page);
  }
  return page;
}

SubtitleCue Engine::TranslateText(const std::string& text, const std::string& sourceLang) {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto& settings = settings_.Get();
  bool usedLocal = false;
  TranslateRequest request{text, sourceLang, settings.targetLang};
  auto translated = RunTranslate(request, usedLocal);
  SubtitleCue cue;
  cue.sourceText = text;
  cue.translatedText = translated.ok ? translated.text : text;
  cue.sourceLang = sourceLang;
  cue.targetLang = settings.targetLang;
  return cue;
}
