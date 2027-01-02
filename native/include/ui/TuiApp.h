#pragma once

#include "CacheStore.h"
#include "Engine.h"
#include "KeyStore.h"
#include "LocalServer.h"
#include "SettingsStore.h"
#include "TraceLog.h"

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

  void PrintBanner() const;
  void PrintMenu() const;
  void EditSettings();
  void EditKeys();
  void ManageCache();
  void AskCacheFirstTime();
  void ShowProviders() const;
  void RunDemoTranslate();
  void ReviewTrace();
};
