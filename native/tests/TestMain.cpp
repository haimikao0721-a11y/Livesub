#include "AppPaths.h"
#include "CacheStore.h"
#include "Engine.h"
#include "HttpClient.h"
#include "JsonUtil.h"
#include "KeyStore.h"
#include "LanguageStore.h"
#include "Providers.h"
#include "SettingsStore.h"
#include "TraceLog.h"

#include <fstream>
#include <iostream>
#include <sstream>

static int failures = 0;

static void Expect(bool condition, const char* message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << "\n";
    failures += 1;
  } else {
    std::cout << "PASS: " << message << "\n";
  }
}

int main() {
  std::string dir = GetAppDataDir();
  SettingsStore settings(JoinPath(dir, "settings.json"));
  settings.Get().cacheEnabled = 1;
  settings.Get().translateProvider = "demo";
  settings.Get().asrProvider = "demo";
  settings.Get().mangaProvider = "demo";
  settings.Get().openMode = true;
  settings.Get().openDict = false;
  settings.Save();
  settings.Get().uiLang = "en";
  settings.Save();
  Expect(settings.Load() && settings.Get().openMode && !settings.Get().openDict && settings.Get().uiLang == "en", "settings load");
  settings.Get().uiLang = "zh";
  settings.Save();
  LoadSharedLanguages("zh");
  Expect(SharedLanguages().ListPacks().size() >= 8, "eight language packs");
  Expect(SharedLanguages().Text("navHome") == "首页", "chinese pack text");
  LoadSharedLanguages("ko");
  Expect(SharedLanguages().UiLang() == "ko" && SharedLanguages().Text("navHome") == "홈", "korean pack text");
  LoadSharedLanguages("es");
  Expect(SharedLanguages().LangName("fr") == "Francés", "spanish language names");
  std::string extraDir = JoinPath(dir, "locales");
  EnsureDirectory(extraDir);
  WriteTextFile(JoinPath(extraDir, "it.json"),
                "{\"code\":\"it\",\"name\":\"Italiano\",\"strings\":{\"navHome\":\"Inizio\"},\"langNames\":{\"it\":\"Italiano\"}}");
  LoadSharedLanguages("it");
  Expect(SharedLanguages().HasPack("it") && SharedLanguages().Text("navHome") == "Inizio", "inserted language pack");
  Expect(DetectLangHint("안녕하세요") == "ko", "detect korean");
  LoadSharedLanguages("ru");
  Expect(SharedLanguages().UiLang() == "ru" && SharedLanguages().Text("navHome") == "Главная", "russian pack text");
  Expect(DetectLangHint("Привет") == "ru", "detect russian");
  LoadSharedLanguages("zh");
  settings.Get().uiLang = "zh";
  settings.Save();
  settings.Get().localLlmModel = "demo-local";
  settings.Get().customUrl = "http://127.0.0.1:11434/v1/chat/completions";
  settings.Get().customModel = "demo-custom";
  settings.Get().awsRegion = "ap-southeast-1";
  settings.Get().providerModels["openai"] = "gpt-4o-mini";
  settings.Save();
  Expect(settings.Load() && settings.Get().localLlmModel == "demo-local", "local llm settings");
  Expect(settings.Get().customModel == "demo-custom" && settings.Get().awsRegion == "ap-southeast-1", "custom and aws settings");
  Expect(settings.Get().providerModels.value("openai", "") == "gpt-4o-mini", "provider model settings");
  settings.Get().localLlmModel.clear();
  settings.Save();
  settings.Get().openMode = false;
  settings.Get().openDict = true;
  settings.Save();

  KeyStore keys(JoinPath(dir, "keys.bin"));
  keys.SetKey("deepseek", "test-key");
  Expect(keys.Save(), "keys save");
  KeyStore loaded(JoinPath(dir, "keys.bin"));
  Expect(loaded.Load() && loaded.GetKey("deepseek") == "test-key", "keys roundtrip");

  CacheStore cache(JoinPath(dir, "cache.sqlite"));
  Expect(cache.Open(), "cache open");
  cache.ClearAll();
  SubtitleCue cue;
  cue.startMs = 0;
  cue.endMs = 1200;
  cue.sourceText = "hello";
  cue.translatedText = "你好";
  cue.sourceLang = "en";
  cue.targetLang = "zh";
  cue.corrected = true;
  Expect(cache.SaveVideoCue("demo://video", cue), "save cue");
  auto loadedCues = cache.LoadVideoCues("demo://video", "zh", 0, 1200);
  Expect(loadedCues.size() == 1 && loadedCues[0].translatedText == "你好", "load cue");

  HttpClient http;
  ProviderHub providers(keys, http, settings);
  TraceLog traceLog(JoinPath(dir, "logs"));
  Engine engine(settings, keys, cache, providers, traceLog);
  VideoChunkRequest request;
  request.mediaKey = "demo://video";
  request.startMs = 0;
  request.endMs = 1200;
  request.preferCache = true;
  auto cached = engine.ProcessVideoChunk(request);
  Expect(cached.ok && cached.cacheHit, "engine cache hit");
  Expect(!cached.traceId.empty(), "video trace id");
  auto events = traceLog.Load(cached.traceId);
  Expect(!events.empty() && events[0].stage == "run", "trace log recorded");
  Expect(traceLog.LogPath().find("logs") != std::string::npos, "log path stays local");
  std::string logText;
  {
    std::ifstream input(traceLog.LogPath());
    std::stringstream buffer;
    buffer << input.rdbuf();
    logText = buffer.str();
  }
  Expect(logText.find("test-key") == std::string::npos, "log does not contain api key");

  MangaPageResult page;
  page.pageKey = "p1";
  page.targetLang = "zh";
  page.sourceLang = "ja";
  MangaBlock block;
  block.translatedText = "你好";
  page.blocks.push_back(block);
  Expect(cache.SaveMangaPage("demo://manga", page), "save manga");
  MangaPageResult loadedPage;
  Expect(cache.LoadMangaPage("demo://manga", "p1", "zh", loadedPage), "load manga");

  settings.Get().openMode = true;
  MangaRequest openRequest;
  openRequest.mediaKey = "demo://open-manga";
  openRequest.pageKey = "open-p1";
  openRequest.mimeType = "image/png";
  auto openPage = engine.ProcessMangaPage(openRequest);
  Expect(openPage.notice.find("demo manga text") == std::string::npos, "open mode does not use demo manga");
  settings.Get().openMode = false;
  settings.Get().translateProvider = "local";
  auto localCue = engine.TranslateText("hello", "en");
  Expect(localCue.translatedText == "hello" || !localCue.translatedText.empty(), "local llm missing keeps a result");
  settings.Get().translateProvider = "demo";
  auto batch = engine.TranslateBatch({"hello", "world"}, "en");
  Expect(batch.size() == 2 && !batch[0].translatedText.empty() && !batch[1].translatedText.empty(), "translate batch");
  SubtitleCue caption;
  caption.startMs = 0;
  caption.endMs = 2000;
  caption.sourceText = "caption hello";
  auto captionResult = engine.TranslateCaptions("demo://caption", {caption}, "en");
  Expect(captionResult.ok && captionResult.cues.size() == 1 && !captionResult.cues[0].translatedText.empty(), "translate captions");
  auto timed = engine.LoadTimedCues("demo://caption", 500, 501);
  Expect(timed.ok && !timed.cues.empty() && !timed.traceId.empty(), "load timed cues");
  Expect(!traceLog.Load(timed.traceId).empty(), "timed cues write a trace");
  VideoChunkRequest emptyAudio;
  emptyAudio.mediaKey = "demo://empty-audio";
  emptyAudio.startMs = 0;
  emptyAudio.endMs = 800;
  emptyAudio.preferCache = false;
  auto emptyResult = engine.ProcessVideoChunk(emptyAudio);
  Expect(!emptyResult.ok && emptyResult.cues.empty() && emptyResult.notice.find("demo speech") == std::string::npos, "empty audio does not invent demo speech");
  Expect(!emptyResult.traceId.empty() && !traceLog.Load(emptyResult.traceId).empty(), "empty audio writes a trace");
  auto translated = engine.TranslateText("trace hello", "en");
  Expect(!translated.translatedText.empty() && !engine.LastTraceId().empty() && engine.LastOk(), "translate returns a trace");
  Expect(traceLog.Load(engine.LastTraceId()).size() >= 2, "translate trace has start and result");
  MangaRequest emptyImage;
  emptyImage.mediaKey = "demo://empty-image";
  emptyImage.pageKey = "empty-p1";
  emptyImage.mimeType = "image/png";
  emptyImage.preferCache = false;
  auto emptyPage = engine.ProcessMangaPage(emptyImage);
  Expect(emptyPage.blocks.empty() && emptyPage.notice.find("demo manga text") == std::string::npos, "empty image does not invent demo manga");

  auto parsedModels = ParseModelList(
      "{\"data\":[{\"id\":\"gpt-4o-mini\",\"architecture\":{\"input_modalities\":[\"text\",\"image\"]}},"
      "{\"id\":\"llama-3.3-70b-versatile\",\"architecture\":{\"input_modalities\":[\"text\"]}}]}");
  Expect(parsedModels.size() == 2 && parsedModels[0].multimodal && !parsedModels[1].multimodal, "model list marks multimodal");
  HttpClient probeClient;
  ProviderHub probeHub(keys, probeClient, settings);
  bool hasAws = false;
  bool hasCustom = false;
  bool hasGoogle = false;
  for (const auto& item : probeHub.ListProviders()) {
    if (item.id == "aws") hasAws = true;
    if (item.id == "custom") hasCustom = true;
    if (item.id == "gemini") hasGoogle = true;
  }
  Expect(hasAws && hasCustom && hasGoogle, "provider list includes aws google custom");
  auto demoLink = probeHub.TestLink("demo");
  Expect(demoLink.ok, "demo link test");

  cache.Close();
  if (failures == 0) {
    std::cout << "ALL TESTS PASSED\n";
    return 0;
  }
  std::cerr << failures << " tests failed\n";
  return 1;
}
