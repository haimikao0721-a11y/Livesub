#include "AppPaths.h"
#include "AudioCapture.h"
#include "CacheStore.h"
#include "Engine.h"
#include "HttpClient.h"
#include "KeyStore.h"
#include "LanguageStore.h"
#include "LocalServer.h"
#include "OverlayWindow.h"
#include "Providers.h"
#include "SettingsStore.h"
#include "TraceLog.h"
#include "GuiApp.h"
#include "TuiApp.h"

#include <chrono>
#include <iostream>
#include <random>
#include <sstream>
#include <thread>

static std::string MakeToken() {
  std::random_device device;
  std::mt19937 generator(device());
  std::uniform_int_distribution<int> dist(0, 15);
  std::ostringstream out;
  for (int i = 0; i < 32; i++) {
    out << std::hex << dist(generator);
  }
  return out.str();
}

int main(int argc, char** argv) {
  std::string dataDir = GetAppDataDir();
  SettingsStore settings(JoinPath(dataDir, "settings.json"));
  KeyStore keys(JoinPath(dataDir, "keys.bin"));
  CacheStore cache(JoinPath(dataDir, "cache.sqlite"));
  settings.Load();
  LoadSharedLanguages(settings.Get().uiLang);
  keys.Load();
  if (!cache.Open()) {
    std::cerr << "无法打开缓存数据库\n";
    return 1;
  }

  std::string tokenPath = JoinPath(dataDir, "token.txt");
  std::string token = ReadTextFile(tokenPath);
  if (token.empty()) {
    token = MakeToken();
    WriteTextFile(tokenPath, token);
  }

  HttpClient httpClient;
  ProviderHub providers(keys, httpClient, settings);
  TraceLog traceLog(JoinPath(dataDir, "logs"));
  Engine engine(settings, keys, cache, providers, traceLog);
  LocalServer server(settings, keys, cache, engine, providers, traceLog, token);
  if (!server.Start()) {
    std::cerr << "本机服务启动失败\n";
    return 1;
  }

  WriteTextFile(JoinPath(dataDir, "runtime.json"),
                std::string("{\"port\":") + std::to_string(server.Port()) + ",\"token\":\"" + token + "\"}");

  bool serviceOnly = false;
  for (int i = 1; i < argc; i++) {
    std::string arg = argv[i];
    if (arg == "--service") {
      serviceOnly = true;
    }
    if (arg == "--help") {
      std::cout << "LiveSub [--service]\n";
      server.Stop();
      cache.Close();
      return 0;
    }
  }

  if (serviceOnly) {
    std::cout << "LiveSub service running on 127.0.0.1:" << server.Port() << std::endl;
    while (true) {
      std::this_thread::sleep_for(std::chrono::seconds(1));
    }
  } else {
    bool useTui = false;
    for (int i = 1; i < argc; i++) {
      if (std::string(argv[i]) == "--tui") {
        useTui = true;
      }
    }
    if (useTui) {
      TuiApp tui(settings, keys, cache, engine, server, traceLog);
      tui.Run();
    } else {
      GuiApp gui(settings, keys, cache, engine, server, traceLog);
      gui.Run();
    }
  }

  server.Stop();
  cache.Close();
  return 0;
}
