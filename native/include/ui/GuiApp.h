#pragma once

#include "CacheStore.h"
#include "Engine.h"
#include "KeyStore.h"
#include "LocalServer.h"
#include "SettingsStore.h"
#include "TraceLog.h"

#include <string>
#include <vector>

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
  void* hwnd_ = nullptr;
  void* font_ = nullptr;
  void* titleFont_ = nullptr;
  void* nav_ = nullptr;
  int page_ = 0;
  std::vector<void*> pageControls_;

  static long long __stdcall WindowProc(void* hwnd, unsigned int message, unsigned long long wParam, long long lParam);
  long long HandleMessage(void* hwnd, unsigned int message, unsigned long long wParam, long long lParam);
  void CreateControls(void* hwnd);
  void* AddControl(const wchar_t* className, const wchar_t* text, unsigned long style, int x, int y, int width, int height, int id);
  void ShowPage(int page);
  void HidePageControls();
  void LayoutPage();
  void LoadEnginePage();
  void SaveEnginePage();
  void SaveKeyPage();
  void RunTranslatePage();
  void RefreshCachePage();
  void RefreshReviewPage();
  void RefreshLocalPage();
  void CopyToken();
  void OpenExtensionFolder();
  std::wstring Utf8ToWide(const std::string& text) const;
  std::string WideToUtf8(const std::wstring& text) const;
  std::string ReadControlText(int id) const;
  void SetControlText(int id, const std::string& text);
  std::string ExtensionDir() const;
};
