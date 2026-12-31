#pragma once

#include "CacheStore.h"
#include "Engine.h"
#include "KeyStore.h"
#include "LocalServer.h"
#include "SettingsStore.h"
#include "TraceLog.h"

class GuiApp {
 public:
  GuiApp(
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
};
