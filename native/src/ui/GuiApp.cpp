#include "GuiApp.h"

#include "AppPaths.h"
#include "HttpClient.h"
#include "Providers.h"

#ifdef _WIN32
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#endif

#include <string>
#include <vector>

enum {
  IdNav = 100,
  IdHomeStatus = 201,
  IdHomePort = 202,
  IdHomeTokenPath = 203,
  IdHomeExtension = 204,
  IdHomeCopy = 205,
  IdHomeOpenExt = 206,
  IdTargetLang = 301,
  IdSourceLang = 302,
  IdAsrEngine = 303,
  IdTranslateEngine = 304,
  IdMangaEngine = 305,
  IdOpenMode = 306,
  IdOpenDict = 307,
  IdEngineSave = 308,
  IdKeyProvider = 401,
  IdKeyValue = 402,
  IdKeySave = 403,
  IdKeyClear = 404,
  IdTranslateInput = 501,
  IdTranslateButton = 502,
  IdTranslateResult = 503,
  IdCacheCount = 601,
  IdCacheOn = 602,
  IdCacheOff = 603,
  IdCacheClear = 604,
  IdStyleSize = 701,
  IdStyleBottom = 702,
  IdStyleSave = 703,
  IdReviewList = 801,
  IdReviewDetail = 802,
  IdProviderList = 901,
  IdLocalStatus = 1001,
  IdLocalDeepSeek = 1002,
  IdLocalUse = 1003,
};

static const wchar_t* NAV_ITEMS[] = {
    L"首页",
    L"语言和引擎",
    L"API 密钥",
    L"试译一句",
    L"缓存",
    L"字幕样式",
    L"运行复查",
    L"服务商说明",
    L"本地大模型",
};

GuiApp::GuiApp(
    SettingsStore& settings,
    KeyStore& keys,
    CacheStore& cache,
    Engine& engine,
    LocalServer& server,
    TraceLog& traceLog)
    : settings_(settings), keys_(keys), cache_(cache), engine_(engine), server_(server), traceLog_(traceLog) {}

std::wstring GuiApp::Utf8ToWide(const std::string& text) const {
#ifdef _WIN32
  if (text.empty()) {
    return L"";
  }
  int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
  std::wstring out(size > 0 ? size - 1 : 0, L'\0');
  if (size > 1) {
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, out.data(), size);
  }
  return out;
#else
  return std::wstring(text.begin(), text.end());
#endif
}

std::string GuiApp::WideToUtf8(const std::wstring& text) const {
#ifdef _WIN32
  if (text.empty()) {
    return "";
  }
  int size = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr);
  std::string out(size > 0 ? size - 1 : 0, '\0');
  if (size > 1) {
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, out.data(), size, nullptr, nullptr);
  }
  return out;
#else
  return std::string(text.begin(), text.end());
#endif
}

std::string GuiApp::ExtensionDir() const {
#ifdef _WIN32
  auto fullPath = [](const std::string& path) {
    char buffer[MAX_PATH];
    DWORD length = GetFullPathNameA(path.c_str(), MAX_PATH, buffer, nullptr);
    if (length > 0 && length < MAX_PATH) {
      return std::string(buffer, length);
    }
    return path;
  };
  std::string installed = fullPath(JoinPath(JoinPath(GetExeDir(), ".."), "extension"));
  if (FileExists(JoinPath(installed, "manifest.json"))) {
    return installed;
  }
  std::string fromBuild = fullPath(JoinPath(JoinPath(JoinPath(GetExeDir(), ".."), ".."), "extension"));
  if (FileExists(JoinPath(fromBuild, "manifest.json"))) {
    return fromBuild;
  }
  return installed;
#else
  return JoinPath(JoinPath(GetExeDir(), ".."), "extension");
#endif
}

void* GuiApp::AddControl(const wchar_t* className, const wchar_t* text, unsigned long style, int x, int y, int width, int height, int id) {
#ifdef _WIN32
  HWND control = CreateWindowExW(
      0,
      className,
      text,
      WS_CHILD | style,
      x,
      y,
      width,
      height,
      static_cast<HWND>(hwnd_),
      reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
      GetModuleHandleW(nullptr),
      nullptr);
  if (control && font_) {
    SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
  }
  pageControls_.push_back(control);
  return control;
#else
  return nullptr;
#endif
}

std::string GuiApp::ReadControlText(int id) const {
#ifdef _WIN32
  HWND control = GetDlgItem(static_cast<HWND>(hwnd_), id);
  if (!control) {
    return "";
  }
  int length = GetWindowTextLengthW(control);
  std::wstring text(length, L'\0');
  GetWindowTextW(control, text.data(), length + 1);
  return WideToUtf8(text);
#else
  return "";
#endif
}

void GuiApp::SetControlText(int id, const std::string& text) {
#ifdef _WIN32
  HWND control = GetDlgItem(static_cast<HWND>(hwnd_), id);
  if (control) {
    SetWindowTextW(control, Utf8ToWide(text).c_str());
  }
#endif
}

void GuiApp::HidePageControls() {
#ifdef _WIN32
  for (void* control : pageControls_) {
    DestroyWindow(static_cast<HWND>(control));
  }
  pageControls_.clear();
#endif
}

void GuiApp::CreateControls(void* hwnd) {
#ifdef _WIN32
  hwnd_ = hwnd;
  font_ = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei UI");
  titleFont_ = CreateFontW(26, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei UI");
  nav_ = CreateWindowExW(
      0,
      L"LISTBOX",
      L"",
      WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL,
      0,
      0,
      180,
      600,
      static_cast<HWND>(hwnd_),
      reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdNav)),
      GetModuleHandleW(nullptr),
      nullptr);
  SendMessageW(static_cast<HWND>(nav_), WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
  for (const wchar_t* item : NAV_ITEMS) {
    SendMessageW(static_cast<HWND>(nav_), LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
  }
  SendMessageW(static_cast<HWND>(nav_), LB_SETCURSEL, 0, 0);
  ShowPage(0);
#endif
}

void GuiApp::ShowPage(int page) {
#ifdef _WIN32
  page_ = page;
  HidePageControls();
  const int left = 208;
  if (page == 0) {
    AddControl(L"STATIC", L"LiveSub", SS_LEFT, left, 24, 420, 36, 200);
    SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), 200), WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);
    AddControl(L"STATIC", L"", SS_LEFT, left, 76, 640, 28, IdHomeStatus);
    AddControl(L"STATIC", L"", SS_LEFT, left, 112, 640, 28, IdHomePort);
    AddControl(L"STATIC", L"", SS_LEFT, left, 148, 640, 48, IdHomeTokenPath);
    AddControl(L"STATIC", L"", SS_LEFT, left, 204, 640, 48, IdHomeExtension);
    AddControl(L"BUTTON", L"复制令牌", BS_PUSHBUTTON, left, 268, 120, 34, IdHomeCopy);
    AddControl(L"BUTTON", L"打开插件目录", BS_PUSHBUTTON, left + 136, 268, 140, 34, IdHomeOpenExt);
    AddControl(L"STATIC", L"浏览器打开扩展管理页，加载插件目录，然后把端口和令牌填进插件。", SS_LEFT, left, 320, 640, 48, 207);
    SetControlText(IdHomeStatus, "本机服务运行中");
    SetControlText(IdHomePort, "端口  " + std::to_string(server_.Port()));
    SetControlText(IdHomeTokenPath, "令牌文件  " + JoinPath(GetAppDataDir(), "token.txt"));
    SetControlText(IdHomeExtension, "插件目录  " + ExtensionDir());
  } else if (page == 1) {
    AddControl(L"STATIC", L"语言和引擎", SS_LEFT, left, 24, 300, 32, 200);
    SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), 200), WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);
    AddControl(L"STATIC", L"目标语言", SS_LEFT, left, 80, 120, 28, 310);
    AddControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, left + 140, 76, 220, 160, IdTargetLang);
    AddControl(L"STATIC", L"源语言", SS_LEFT, left, 124, 120, 28, 311);
    AddControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, left + 140, 120, 220, 160, IdSourceLang);
    AddControl(L"STATIC", L"识别引擎", SS_LEFT, left, 168, 120, 28, 312);
    AddControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, left + 140, 164, 220, 160, IdAsrEngine);
    AddControl(L"STATIC", L"翻译引擎", SS_LEFT, left, 212, 120, 28, 313);
    AddControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, left + 140, 208, 220, 160, IdTranslateEngine);
    AddControl(L"STATIC", L"漫画引擎", SS_LEFT, left, 256, 120, 28, 314);
    AddControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, left + 140, 252, 220, 160, IdMangaEngine);
    AddControl(L"BUTTON", L"宽松模式", BS_AUTOCHECKBOX, left, 304, 160, 28, IdOpenMode);
    AddControl(L"BUTTON", L"内置词典", BS_AUTOCHECKBOX, left + 180, 304, 160, 28, IdOpenDict);
    AddControl(L"BUTTON", L"保存", BS_PUSHBUTTON, left, 356, 120, 34, IdEngineSave);
    LoadEnginePage();
  } else if (page == 2) {
    AddControl(L"STATIC", L"API 密钥", SS_LEFT, left, 24, 300, 32, 200);
    SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), 200), WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);
    AddControl(L"STATIC", L"密钥只保存在这台电脑，不会发给网页。", SS_LEFT, left, 68, 520, 28, 405);
    AddControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, left, 112, 220, 180, IdKeyProvider);
    AddControl(L"EDIT", L"", ES_AUTOHSCROLL | ES_PASSWORD | WS_BORDER, left, 160, 360, 32, IdKeyValue);
    AddControl(L"BUTTON", L"保存密钥", BS_PUSHBUTTON, left, 212, 120, 34, IdKeySave);
    AddControl(L"BUTTON", L"清除密钥", BS_PUSHBUTTON, left + 136, 212, 120, 34, IdKeyClear);
    HWND provider = GetDlgItem(static_cast<HWND>(hwnd_), IdKeyProvider);
    for (const wchar_t* name : {L"deepseek", L"kimi", L"gemini", L"openai", L"claude", L"aliyun"}) {
      SendMessageW(provider, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name));
    }
    SendMessageW(provider, CB_SETCURSEL, 0, 0);
  } else if (page == 3) {
    AddControl(L"STATIC", L"试译一句", SS_LEFT, left, 24, 300, 32, 200);
    SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), 200), WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);
    AddControl(L"EDIT", L"", ES_MULTILINE | ES_AUTOVSCROLL | WS_BORDER | WS_VSCROLL, left, 76, 560, 120, IdTranslateInput);
    AddControl(L"BUTTON", L"翻译", BS_PUSHBUTTON, left, 212, 120, 34, IdTranslateButton);
    AddControl(L"EDIT", L"", ES_MULTILINE | ES_READONLY | WS_BORDER | WS_VSCROLL, left, 264, 560, 140, IdTranslateResult);
  } else if (page == 4) {
    AddControl(L"STATIC", L"缓存", SS_LEFT, left, 24, 300, 32, 200);
    SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), 200), WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);
    AddControl(L"STATIC", L"", SS_LEFT, left, 76, 420, 28, IdCacheCount);
    AddControl(L"BUTTON", L"开启缓存", BS_PUSHBUTTON, left, 124, 120, 34, IdCacheOn);
    AddControl(L"BUTTON", L"关闭缓存", BS_PUSHBUTTON, left + 136, 124, 120, 34, IdCacheOff);
    AddControl(L"BUTTON", L"清空缓存", BS_PUSHBUTTON, left + 272, 124, 120, 34, IdCacheClear);
    RefreshCachePage();
  } else if (page == 5) {
    AddControl(L"STATIC", L"字幕样式", SS_LEFT, left, 24, 300, 32, 200);
    SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), 200), WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);
    AddControl(L"STATIC", L"字号", SS_LEFT, left, 84, 120, 28, 704);
    AddControl(L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER, left + 140, 80, 120, 32, IdStyleSize);
    AddControl(L"STATIC", L"底部偏移", SS_LEFT, left, 132, 120, 28, 705);
    AddControl(L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER, left + 140, 128, 120, 32, IdStyleBottom);
    AddControl(L"BUTTON", L"保存", BS_PUSHBUTTON, left, 184, 120, 34, IdStyleSave);
    SetControlText(IdStyleSize, std::to_string(settings_.Get().overlay.fontSize));
    SetControlText(IdStyleBottom, std::to_string(settings_.Get().overlay.bottomOffset));
  } else if (page == 6) {
    AddControl(L"STATIC", L"运行复查", SS_LEFT, left, 24, 300, 32, 200);
    SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), 200), WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);
    AddControl(L"LISTBOX", L"", LBS_NOTIFY | WS_BORDER | WS_VSCROLL, left, 72, 560, 160, IdReviewList);
    AddControl(L"EDIT", L"", ES_MULTILINE | ES_READONLY | WS_BORDER | WS_VSCROLL, left, 248, 560, 220, IdReviewDetail);
    RefreshReviewPage();
  } else if (page == 7) {
    AddControl(L"STATIC", L"服务商说明", SS_LEFT, left, 24, 300, 32, 200);
    SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), 200), WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);
    AddControl(L"LISTBOX", L"", WS_BORDER | WS_VSCROLL, left, 72, 560, 360, IdProviderList);
    HttpClient httpClient;
    ProviderHub providers(keys_, httpClient, settings_);
    HWND list = GetDlgItem(static_cast<HWND>(hwnd_), IdProviderList);
    for (const auto& item : providers.ListProviders()) {
      std::wstring line = Utf8ToWide(item.displayName + "    " + item.costLevel + "    " + item.notes);
      SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
  } else if (page == 8) {
    AddControl(L"STATIC", L"本地大模型", SS_LEFT, left, 24, 300, 32, 200);
    SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), 200), WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), TRUE);
    AddControl(L"STATIC", L"本地大模型是可选项，默认不安装。", SS_LEFT, left, 72, 520, 28, 1004);
    AddControl(L"STATIC", L"", SS_LEFT, left, 112, 560, 64, IdLocalStatus);
    AddControl(L"BUTTON", L"改用 DeepSeek", BS_PUSHBUTTON, left, 196, 140, 34, IdLocalDeepSeek);
    AddControl(L"BUTTON", L"改用本地大模型", BS_PUSHBUTTON, left + 156, 196, 160, 34, IdLocalUse);
    RefreshLocalPage();
  }
  for (void* control : pageControls_) {
    ShowWindow(static_cast<HWND>(control), SW_SHOW);
  }
#endif
}

void GuiApp::LoadEnginePage() {
#ifdef _WIN32
  auto fillLang = [&](int id, bool allowAuto, const std::string& current) {
    HWND combo = GetDlgItem(static_cast<HWND>(hwnd_), id);
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    std::vector<std::pair<std::string, std::wstring>> items;
    if (allowAuto) items.push_back({"auto", L"自动"});
    items.push_back({"zh", L"中文"});
    items.push_back({"en", L"英语"});
    items.push_back({"ja", L"日语"});
    int selected = 0;
    for (int index = 0; index < static_cast<int>(items.size()); ++index) {
      SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(items[index].second.c_str()));
      if (items[index].first == current) selected = index;
    }
    SendMessageW(combo, CB_SETCURSEL, selected, 0);
  };
  auto fillEngine = [&](int id, const std::string& current) {
    HWND combo = GetDlgItem(static_cast<HWND>(hwnd_), id);
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    const wchar_t* names[] = {L"DeepSeek", L"本地大模型", L"演示模式"};
    const char* ids[] = {"deepseek", "local", "demo"};
    int selected = 0;
    for (int index = 0; index < 3; ++index) {
      SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(names[index]));
      if (current == ids[index]) selected = index;
    }
    SendMessageW(combo, CB_SETCURSEL, selected, 0);
  };
  const auto& settings = settings_.Get();
  fillLang(IdTargetLang, false, settings.targetLang);
  fillLang(IdSourceLang, true, settings.sourceLang);
  fillEngine(IdAsrEngine, settings.asrProvider);
  fillEngine(IdTranslateEngine, settings.translateProvider);
  fillEngine(IdMangaEngine, settings.mangaProvider);
  SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), IdOpenMode), BM_SETCHECK, settings.openMode ? BST_CHECKED : BST_UNCHECKED, 0);
  SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), IdOpenDict), BM_SETCHECK, settings.openDict ? BST_CHECKED : BST_UNCHECKED, 0);
#endif
}

void GuiApp::SaveEnginePage() {
#ifdef _WIN32
  auto langAt = [&](int id, bool allowAuto) {
    int index = static_cast<int>(SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), id), CB_GETCURSEL, 0, 0));
    std::vector<std::string> items;
    if (allowAuto) items.push_back("auto");
    items.push_back("zh");
    items.push_back("en");
    items.push_back("ja");
    if (index < 0 || index >= static_cast<int>(items.size())) return items.front();
    return items[index];
  };
  auto engineAt = [&](int id) {
    int index = static_cast<int>(SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), id), CB_GETCURSEL, 0, 0));
    if (index == 1) return std::string("local");
    if (index == 2) return std::string("demo");
    return std::string("deepseek");
  };
  auto& settings = settings_.Get();
  settings.targetLang = langAt(IdTargetLang, false);
  settings.sourceLang = langAt(IdSourceLang, true);
  settings.asrProvider = engineAt(IdAsrEngine);
  settings.translateProvider = engineAt(IdTranslateEngine);
  settings.mangaProvider = engineAt(IdMangaEngine);
  settings.openMode = SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), IdOpenMode), BM_GETCHECK, 0, 0) == BST_CHECKED;
  settings.openDict = SendMessageW(GetDlgItem(static_cast<HWND>(hwnd_), IdOpenDict), BM_GETCHECK, 0, 0) == BST_CHECKED;
  settings_.Save();
  MessageBoxW(static_cast<HWND>(hwnd_), L"设置已保存。", L"LiveSub", MB_OK | MB_ICONINFORMATION);
#endif
}

void GuiApp::SaveKeyPage() {
#ifdef _WIN32
  HWND provider = GetDlgItem(static_cast<HWND>(hwnd_), IdKeyProvider);
  int index = static_cast<int>(SendMessageW(provider, CB_GETCURSEL, 0, 0));
  wchar_t name[32] = {};
  SendMessageW(provider, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(name));
  keys_.SetKey(WideToUtf8(name), ReadControlText(IdKeyValue));
  keys_.Save();
  SetControlText(IdKeyValue, "");
  MessageBoxW(static_cast<HWND>(hwnd_), L"密钥已保存到本机。", L"LiveSub", MB_OK | MB_ICONINFORMATION);
#endif
}

void GuiApp::RunTranslatePage() {
  std::string text = ReadControlText(IdTranslateInput);
  if (text.empty()) {
    return;
  }
  auto cue = engine_.TranslateText(text, settings_.Get().sourceLang);
  SetControlText(IdTranslateResult, cue.translatedText);
}

void GuiApp::RefreshCachePage() {
  std::string state = settings_.Get().cacheEnabled == 1 ? "已开启" : "已关闭";
  SetControlText(IdCacheCount, "缓存字幕条数  " + std::to_string(cache_.CountCues()) + "    " + state);
}

void GuiApp::RefreshReviewPage() {
#ifdef _WIN32
  HWND list = GetDlgItem(static_cast<HWND>(hwnd_), IdReviewList);
  SendMessageW(list, LB_RESETCONTENT, 0, 0);
  auto recent = traceLog_.RecentTraceIds(20);
  if (recent.empty()) {
    SetControlText(IdReviewDetail, "还没有可复查的运行记录。");
    return;
  }
  for (const auto& id : recent) {
    std::wstring line = Utf8ToWide(id);
    SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
  }
#endif
}

void GuiApp::RefreshLocalPage() {
  HttpClient httpClient;
  ProviderHub providers(keys_, httpClient, settings_);
  bool available = providers.LocalLlmAvailable();
  std::string text = "接口  " + settings_.Get().localLlmUrl + "\r\n";
  text += available ? "已检测到本机模型服务" : "未检测到本机模型服务";
  if (available) {
    text += "\r\n模型  " + providers.LocalLlmModel();
  }
  SetControlText(IdLocalStatus, text);
}

void GuiApp::CopyToken() {
#ifdef _WIN32
  std::string token = ReadTextFile(JoinPath(GetAppDataDir(), "token.txt"));
  if (!OpenClipboard(static_cast<HWND>(hwnd_))) {
    return;
  }
  EmptyClipboard();
  std::wstring wide = Utf8ToWide(token);
  HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (wide.size() + 1) * sizeof(wchar_t));
  if (memory) {
    wchar_t* locked = static_cast<wchar_t*>(GlobalLock(memory));
    memcpy(locked, wide.c_str(), (wide.size() + 1) * sizeof(wchar_t));
    GlobalUnlock(memory);
    SetClipboardData(CF_UNICODETEXT, memory);
  }
  CloseClipboard();
  MessageBoxW(static_cast<HWND>(hwnd_), L"令牌已复制。", L"LiveSub", MB_OK | MB_ICONINFORMATION);
#endif
}

void GuiApp::OpenExtensionFolder() {
#ifdef _WIN32
  std::wstring path = Utf8ToWide(ExtensionDir());
  ShellExecuteW(static_cast<HWND>(hwnd_), L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#endif
}

long long __stdcall GuiApp::WindowProc(void* hwnd, unsigned int message, unsigned long long wParam, long long lParam) {
#ifdef _WIN32
  if (message == WM_NCCREATE) {
    auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
    SetWindowLongPtrW(static_cast<HWND>(hwnd), GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
  }
  auto* app = reinterpret_cast<GuiApp*>(GetWindowLongPtrW(static_cast<HWND>(hwnd), GWLP_USERDATA));
  if (app) {
    return app->HandleMessage(hwnd, message, wParam, lParam);
  }
  return DefWindowProcW(static_cast<HWND>(hwnd), message, static_cast<WPARAM>(wParam), static_cast<LPARAM>(lParam));
#else
  return 0;
#endif
}

long long GuiApp::HandleMessage(void* hwnd, unsigned int message, unsigned long long wParam, long long lParam) {
#ifdef _WIN32
  HWND window = static_cast<HWND>(hwnd);
  if (message == WM_CREATE) {
    hwnd_ = window;
    CreateControls(window);
    return 0;
  }
  if (message == WM_COMMAND) {
    int id = LOWORD(wParam);
    int code = HIWORD(wParam);
    if (id == IdNav && code == LBN_SELCHANGE) {
      int selected = static_cast<int>(SendMessageW(static_cast<HWND>(nav_), LB_GETCURSEL, 0, 0));
      if (selected >= 0) ShowPage(selected);
      return 0;
    }
    if (id == IdHomeCopy) CopyToken();
    if (id == IdHomeOpenExt) OpenExtensionFolder();
    if (id == IdEngineSave) SaveEnginePage();
    if (id == IdKeySave) SaveKeyPage();
    if (id == IdKeyClear) {
      SetControlText(IdKeyValue, "");
      SaveKeyPage();
    }
    if (id == IdTranslateButton) RunTranslatePage();
    if (id == IdCacheOn) {
      settings_.Get().cacheEnabled = 1;
      settings_.Save();
      RefreshCachePage();
    }
    if (id == IdCacheOff) {
      settings_.Get().cacheEnabled = 0;
      settings_.Save();
      RefreshCachePage();
    }
    if (id == IdCacheClear) {
      cache_.ClearAll();
      RefreshCachePage();
    }
    if (id == IdStyleSave) {
      settings_.Get().overlay.fontSize = std::atoi(ReadControlText(IdStyleSize).c_str());
      settings_.Get().overlay.bottomOffset = std::atoi(ReadControlText(IdStyleBottom).c_str());
      settings_.Save();
      MessageBoxW(window, L"字幕样式已保存。", L"LiveSub", MB_OK | MB_ICONINFORMATION);
    }
    if (id == IdReviewList && code == LBN_SELCHANGE) {
      int selected = static_cast<int>(SendMessageW(GetDlgItem(window, IdReviewList), LB_GETCURSEL, 0, 0));
      auto recent = traceLog_.RecentTraceIds(20);
      if (selected >= 0 && selected < static_cast<int>(recent.size())) {
        std::string detail;
        for (const auto& event : traceLog_.Load(recent[selected])) {
          detail += event.stage + "  " + event.result + "  " + event.message + "\r\n";
        }
        SetControlText(IdReviewDetail, detail);
      }
    }
    if (id == IdLocalDeepSeek) {
      settings_.Get().translateProvider = "deepseek";
      settings_.Get().mangaProvider = "deepseek";
      settings_.Get().openMode = false;
      settings_.Save();
      RefreshLocalPage();
    }
    if (id == IdLocalUse) {
      HttpClient httpClient;
      ProviderHub providers(keys_, httpClient, settings_);
      if (!providers.LocalLlmAvailable()) {
        MessageBoxW(window, L"还没有检测到本地大模型。", L"LiveSub", MB_OK | MB_ICONINFORMATION);
      } else {
        settings_.Get().translateProvider = "local";
        settings_.Get().mangaProvider = "local";
        settings_.Save();
        RefreshLocalPage();
      }
    }
    return 0;
  }
  if (message == WM_CTLCOLORSTATIC || message == WM_CTLCOLORLISTBOX || message == WM_CTLCOLOREDIT || message == WM_CTLCOLORBTN) {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetBkColor(dc, RGB(255, 255, 255));
    SetTextColor(dc, RGB(28, 33, 40));
    static HBRUSH brush = CreateSolidBrush(RGB(255, 255, 255));
    return reinterpret_cast<long long>(brush);
  }
  if (message == WM_DESTROY) {
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(window, message, static_cast<WPARAM>(wParam), static_cast<LPARAM>(lParam));
#else
  return 0;
#endif
}

int GuiApp::Run() {
#ifdef _WIN32
  INITCOMMONCONTROLSEX controls;
  controls.dwSize = sizeof(controls);
  controls.dwICC = ICC_STANDARD_CLASSES;
  InitCommonControlsEx(&controls);

  WNDCLASSW windowClass = {};
  windowClass.lpfnWndProc = reinterpret_cast<WNDPROC>(WindowProc);
  windowClass.hInstance = GetModuleHandleW(nullptr);
  windowClass.lpszClassName = L"LiveSubGuiWindow";
  windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
  windowClass.hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
  RegisterClassW(&windowClass);

  HWND window = CreateWindowExW(
      0,
      L"LiveSubGuiWindow",
      L"LiveSub",
      WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT,
      CW_USEDEFAULT,
      980,
      680,
      nullptr,
      nullptr,
      GetModuleHandleW(nullptr),
      this);
  if (!window) {
    return 1;
  }
  hwnd_ = window;
  ShowWindow(window, SW_SHOW);
  UpdateWindow(window);
  ShowWindow(GetConsoleWindow(), SW_HIDE);

  MSG message;
  while (GetMessageW(&message, nullptr, 0, 0) > 0) {
    TranslateMessage(&message);
    DispatchMessageW(&message);
  }
  if (font_) DeleteObject(static_cast<HFONT>(font_));
  if (titleFont_) DeleteObject(static_cast<HFONT>(titleFont_));
  return 0;
#else
  return 1;
#endif
}
