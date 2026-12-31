#pragma once

#include "CacheStore.h"
#include "Engine.h"
#include "KeyStore.h"
#include "LocalServer.h"
#include "SettingsStore.h"
#include "TraceLog.h"
#include "TuiConsole.h"

#include <string>
#include <vector>

class TuiApp {
 public:
  TuiApp(
      SettingsStore& settings,
      KeyStore& keys,
      CacheStore& cache,
      Engine& engine,
      LocalServer& server,
      TraceLog& traceLog);
  int Run();

 private:
  SettingsStore& settings_;
  KeyStore& keys_;
  CacheStore& cache_;
  Engine& engine_;
  LocalServer& server_;
  TraceLog& traceLog_;
  TuiConsole console_;
  int screen_ = 0;
  int selected_ = 0;
  int field_ = 0;
  std::string draft_;
  std::string notice_;
  std::string resultText_;
  std::vector<std::string> reviewLines_;

  std::string Text(const char* key) const;
  std::string LangName(const std::string& code) const;
  std::string EngineName(const std::string& code) const;
  void Draw();
  void DrawHeader();
  void DrawFooter();
  void DrawHome();
  void DrawEngine();
  void DrawKeys();
  void DrawProviders();
  void DrawCache();
  void DrawTranslate();
  void DrawStyle();
  void DrawReview();
  void DrawLocalModel();
  void DrawHelp();
  void HandleKey(const TuiKey& key);
  void OpenSelected();
  void ChangeField(int delta);
  void SubmitDraft();
  void AskCacheFirstTime();
  std::string TokenText() const;
  std::string ExtensionDir() const;
};
