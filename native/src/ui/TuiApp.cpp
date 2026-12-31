#include "TuiApp.h"

#include "AppPaths.h"
#include "HttpClient.h"
#include "Providers.h"

#include <map>

#ifdef _WIN32
#include <windows.h>
#endif

static std::string FullPath(const std::string& path) {
#ifdef _WIN32
  char buffer[MAX_PATH];
  DWORD length = GetFullPathNameA(path.c_str(), MAX_PATH, buffer, nullptr);
  if (length > 0 && length < MAX_PATH) {
    return std::string(buffer, length);
  }
#endif
  return path;
}

enum {
  ScreenHome = 0,
  ScreenEngine = 1,
  ScreenKeys = 2,
  ScreenProviders = 3,
  ScreenCache = 4,
  ScreenTranslate = 5,
  ScreenStyle = 6,
  ScreenReview = 7,
  ScreenLocalModel = 8,
  ScreenHelp = 9,
};

static const char* HOME_KEYS[] = {
    "menuEngine",
    "menuKeys",
    "menuTranslate",
    "menuCache",
    "menuStyle",
    "menuReview",
    "menuProviders",
    "menuLocal",
};
static const int HOME_COUNT = 8;
static const int HOME_SCREENS[] = {
    ScreenEngine,
    ScreenKeys,
    ScreenTranslate,
    ScreenCache,
    ScreenStyle,
    ScreenReview,
    ScreenProviders,
    ScreenLocalModel,
};

static std::string WideToUtf8(wchar_t ch) {
  std::string out;
  if (ch < 0x80) {
    out.push_back(static_cast<char>(ch));
  } else if (ch < 0x800) {
    out.push_back(static_cast<char>(0xC0 | (ch >> 6)));
    out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
  } else {
    out.push_back(static_cast<char>(0xE0 | (ch >> 12)));
    out.push_back(static_cast<char>(0x80 | ((ch >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
  }
  return out;
}

static std::string ClipText(const std::string& text, int width) {
  if (width <= 0) {
    return "";
  }
  std::string out;
  int used = 0;
  for (size_t i = 0; i < text.size();) {
    unsigned char ch = static_cast<unsigned char>(text[i]);
    size_t step = 1;
    int cells = 1;
    if ((ch & 0x80) == 0) {
      step = 1;
    } else if ((ch & 0xE0) == 0xC0) {
      step = 2;
    } else if ((ch & 0xF0) == 0xE0) {
      step = 3;
      cells = 2;
    } else if ((ch & 0xF8) == 0xF0) {
      step = 4;
      cells = 2;
    }
    if (i + step > text.size() || used + cells > width) {
      break;
    }
    out.append(text, i, step);
    used += cells;
    i += step;
  }
  return out;
}

TuiApp::TuiApp(
    SettingsStore& settings,
    KeyStore& keys,
    CacheStore& cache,
    Engine& engine,
    LocalServer& server,
    TraceLog& traceLog)
    : settings_(settings), keys_(keys), cache_(cache), engine_(engine), server_(server), traceLog_(traceLog) {}

std::string TuiApp::Text(const char* key) const {
  const std::string lang = settings_.Get().uiLang;
  static const std::map<std::string, std::map<std::string, std::string>> table = {
      {"zh",
       {{"title", "LiveSub"},
        {"running", "本机服务运行中"},
        {"homeHint", "用方向键选择，按 Enter 打开。浏览器加载 extension 后，把端口和令牌填进插件。"},
        {"tokenPath", "令牌文件"},
        {"extension", "插件目录"},
        {"copyHint", "按 C 复制令牌"},
        {"menuEngine", "语言和引擎"},
        {"menuKeys", "API 密钥"},
        {"menuTranslate", "试译一句"},
        {"menuCache", "缓存"},
        {"menuStyle", "字幕样式"},
        {"menuReview", "运行复查"},
        {"menuProviders", "服务商说明"},
        {"menuLocal", "本地大模型"},
        {"footer", "↑↓ 选择   Enter 打开   Esc 返回   C 复制令牌   ? 快捷键   Q 退出"},
        {"target", "目标语言"},
        {"source", "源语言"},
        {"asr", "识别引擎"},
        {"translate", "翻译引擎"},
        {"manga", "漫画引擎"},
        {"openMode", "宽松模式"},
        {"openDict", "内置词典"},
        {"on", "开"},
        {"off", "关"},
        {"keysHint", "选择服务商后按 Enter，输入密钥再按 Enter 保存。留空并回车会清除。"},
        {"saved", "已保存到本机。"},
        {"translateHint", "输入原文后按 Enter。结果会显示在下方。"},
        {"cacheCount", "缓存字幕条数"},
        {"cacheOn", "开启缓存"},
        {"cacheOff", "关闭缓存"},
        {"cacheClear", "清空缓存"},
        {"reviewHint", "选择一条最近记录，按 Enter 查看。"},
        {"localHint", "本地大模型是可选项，默认不安装。"},
        {"helpTitle", "快捷键"},
        {"helpBody", "方向键移动，Enter 确认，Esc 返回上一层，C 复制令牌，Q 退出。"},
        {"copied", "令牌已复制。"},
        {"cacheAsk", "是否开启本地缓存？按 Y 开启，按 N 关闭。缓存只保存在这台电脑。"},
        {"noTrace", "还没有可复查的运行记录。"},
        {"styleSize", "字号"},
        {"styleBottom", "底部偏移"}}},
      {"en",
       {{"title", "LiveSub"},
        {"running", "Local service running"},
        {"homeHint", "Use arrows to choose, Enter to open. Load the extension folder, then paste the port and token."},
        {"tokenPath", "Token file"},
        {"extension", "Extension folder"},
        {"copyHint", "Press C to copy the token"},
        {"menuEngine", "Language and engine"},
        {"menuKeys", "API keys"},
        {"menuTranslate", "Translate one line"},
        {"menuCache", "Cache"},
        {"menuStyle", "Subtitle style"},
        {"menuReview", "Run review"},
        {"menuProviders", "Providers"},
        {"menuLocal", "Local model"},
        {"footer", "Arrows move   Enter open   Esc back   C copy token   ? help   Q quit"},
        {"target", "Target language"},
        {"source", "Source language"},
        {"asr", "Speech engine"},
        {"translate", "Translate engine"},
        {"manga", "Manga engine"},
        {"openMode", "Open mode"},
        {"openDict", "Built-in dictionary"},
        {"on", "On"},
        {"off", "Off"},
        {"keysHint", "Select a provider, press Enter, type the key, then Enter to save. Empty Enter clears it."},
        {"saved", "Saved on this computer."},
        {"translateHint", "Type a sentence and press Enter. The result appears below."},
        {"cacheCount", "Cached subtitle lines"},
        {"cacheOn", "Turn cache on"},
        {"cacheOff", "Turn cache off"},
        {"cacheClear", "Clear cache"},
        {"reviewHint", "Select a recent run and press Enter."},
        {"localHint", "A local large model is optional and is not installed by default."},
        {"helpTitle", "Shortcuts"},
        {"helpBody", "Arrows move, Enter confirms, Esc goes back, C copies the token, Q quits."},
        {"copied", "Token copied."},
        {"cacheAsk", "Turn on local cache? Press Y for yes, N for no. Cache stays on this computer."},
        {"noTrace", "There is no run record to review yet."},
        {"styleSize", "Font size"},
        {"styleBottom", "Bottom offset"}}},
      {"ja",
       {{"title", "LiveSub"},
        {"running", "ローカルサービス実行中"},
        {"homeHint", "矢印で選び、Enter で開きます。extension を読み込み、ポートとトークンを入力してください。"},
        {"tokenPath", "トークンファイル"},
        {"extension", "拡張機能フォルダー"},
        {"copyHint", "C でトークンをコピー"},
        {"menuEngine", "言語とエンジン"},
        {"menuKeys", "API キー"},
        {"menuTranslate", "一文を翻訳"},
        {"menuCache", "キャッシュ"},
        {"menuStyle", "字幕スタイル"},
        {"menuReview", "実行の確認"},
        {"menuProviders", "サービス説明"},
        {"menuLocal", "ローカルモデル"},
        {"footer", "↑↓ 選択   Enter 開く   Esc 戻る   C トークンコピー   ? ヘルプ   Q 終了"},
        {"target", "翻訳先"},
        {"source", "原文言語"},
        {"asr", "認識エンジン"},
        {"translate", "翻訳エンジン"},
        {"manga", "漫画エンジン"},
        {"openMode", "オープンモード"},
        {"openDict", "内蔵辞書"},
        {"on", "オン"},
        {"off", "オフ"},
        {"keysHint", "サービスを選び Enter、キーを入力して Enter で保存します。空のまま Enter で削除します。"},
        {"saved", "このパソコンに保存しました。"},
        {"translateHint", "原文を入力して Enter。結果は下に表示されます。"},
        {"cacheCount", "キャッシュ件数"},
        {"cacheOn", "キャッシュをオン"},
        {"cacheOff", "キャッシュをオフ"},
        {"cacheClear", "キャッシュを消去"},
        {"reviewHint", "最近の記録を選び Enter で表示します。"},
        {"localHint", "ローカル大規模モデルは任意で、初期状態では入りません。"},
        {"helpTitle", "ショートカット"},
        {"helpBody", "矢印で移動、Enter で決定、Esc で戻る、C でトークンをコピー、Q で終了。"},
        {"copied", "トークンをコピーしました。"},
        {"cacheAsk", "ローカルキャッシュをオンにしますか？ Y でオン、N でオフ。"},
        {"noTrace", "確認できる実行記録はまだありません。"},
        {"styleSize", "文字サイズ"},
        {"styleBottom", "下からの位置"}}},
  };
  std::string use = table.count(lang) ? lang : "zh";
  auto found = table.at(use).find(key);
  if (found == table.at(use).end()) {
    return key;
  }
  return found->second;
}

std::string TuiApp::LangName(const std::string& code) const {
  if (code == "zh") return settings_.Get().uiLang == "en" ? "Chinese" : settings_.Get().uiLang == "ja" ? "中国語" : "中文";
  if (code == "en") return settings_.Get().uiLang == "ja" ? "英語" : settings_.Get().uiLang == "zh" ? "英语" : "English";
  if (code == "ja") return settings_.Get().uiLang == "en" ? "Japanese" : settings_.Get().uiLang == "zh" ? "日语" : "日本語";
  if (code == "auto") return settings_.Get().uiLang == "en" ? "Auto" : settings_.Get().uiLang == "ja" ? "自動" : "自动";
  return code;
}

std::string TuiApp::EngineName(const std::string& code) const {
  if (code == "deepseek") return "DeepSeek";
  if (code == "local") return Text("menuLocal");
  if (code == "demo") return settings_.Get().uiLang == "en" ? "Demo" : settings_.Get().uiLang == "ja" ? "デモ" : "演示模式";
  if (code == "kimi") return "Kimi";
  if (code == "gemini") return "Gemini";
  if (code == "openai") return "OpenAI";
  return code;
}

std::string TuiApp::TokenText() const {
  return ReadTextFile(JoinPath(GetAppDataDir(), "token.txt"));
}

std::string TuiApp::ExtensionDir() const {
  std::string installed = FullPath(JoinPath(JoinPath(GetExeDir(), ".."), "extension"));
  if (FileExists(JoinPath(installed, "manifest.json"))) {
    return installed;
  }
  std::string fromBuild = FullPath(JoinPath(JoinPath(JoinPath(GetExeDir(), ".."), ".."), "extension"));
  if (FileExists(JoinPath(fromBuild, "manifest.json"))) {
    return fromBuild;
  }
  return installed;
}

void TuiApp::DrawHeader() {
  console_.Fill(0, 1);
  std::string right = Text("running") + "  127.0.0.1:" + std::to_string(server_.Port());
  console_.WriteAt(2, 0, Text("title"), 5);
  int rightX = console_.Width() - static_cast<int>(right.size()) - 2;
  if (rightX < 12) rightX = 12;
  console_.WriteAt(rightX, 0, right, 4);
  console_.WriteAt(0, 1, std::string(static_cast<size_t>(console_.Width()), '-'), 2);
}

void TuiApp::DrawFooter() {
  int y = console_.Height() - 2;
  console_.WriteAt(0, y, std::string(static_cast<size_t>(console_.Width()), '-'), 2);
  console_.WriteAt(2, y + 1, ClipText(notice_.empty() ? Text("footer") : notice_, console_.Width() - 4), notice_.empty() ? 2 : 3);
}

void TuiApp::DrawHome() {
  const auto& settings = settings_.Get();
  console_.WriteAt(2, 3, ClipText(Text("homeHint"), console_.Width() - 4), 0);
  console_.WriteAt(2, 5, Text("tokenPath") + ": " + JoinPath(GetAppDataDir(), "token.txt"), 2);
  console_.WriteAt(2, 6, Text("extension") + ": " + ExtensionDir(), 2);
  console_.WriteAt(2, 7, Text("copyHint"), 1);
  for (int index = 0; index < HOME_COUNT; ++index) {
    std::string line = (index == selected_ ? "> " : "  ") + Text(HOME_KEYS[index]);
    console_.WriteAt(2, 9 + index, line, index == selected_ ? 1 : 0);
  }
  std::string summary = Text("target") + " " + LangName(settings.targetLang) + "    " + Text("translate") + " " +
                        EngineName(settings.translateProvider) + "    " + Text("openMode") + " " +
                        (settings.openMode ? Text("on") : Text("off"));
  console_.WriteAt(2, 18, ClipText(summary, console_.Width() - 4), 2);
}

void TuiApp::DrawEngine() {
  const auto& settings = settings_.Get();
  std::vector<std::string> rows = {
      Text("target") + "    " + LangName(settings.targetLang),
      Text("source") + "    " + LangName(settings.sourceLang),
      Text("asr") + "    " + EngineName(settings.asrProvider),
      Text("translate") + "    " + EngineName(settings.translateProvider),
      Text("manga") + "    " + EngineName(settings.mangaProvider),
      Text("openMode") + "    " + (settings.openMode ? Text("on") : Text("off")),
      Text("openDict") + "    " + (settings.openDict ? Text("on") : Text("off")),
  };
  console_.WriteAt(2, 3, Text("menuEngine"), 5);
  console_.WriteAt(2, 4, settings_.Get().uiLang == "en" ? "Left/Right changes the selected row." : "左右键修改当前这一行。", 2);
  for (int index = 0; index < static_cast<int>(rows.size()); ++index) {
    console_.WriteAt(2, 6 + index, (index == field_ ? "> " : "  ") + rows[index], index == field_ ? 1 : 0);
  }
}

void TuiApp::DrawKeys() {
  static const char* providers[] = {"deepseek", "kimi", "gemini", "openai", "claude", "aliyun"};
  console_.WriteAt(2, 3, Text("menuKeys"), 5);
  console_.WriteAt(2, 4, ClipText(Text("keysHint"), console_.Width() - 4), 2);
  for (int index = 0; index < 6; ++index) {
    std::string state = keys_.HasKey(providers[index]) ? Text("on") : Text("off");
    console_.WriteAt(2, 6 + index, std::string(index == field_ ? "> " : "  ") + providers[index] + "    " + state, index == field_ ? 1 : 0);
  }
  if (!draft_.empty() || screen_ == ScreenKeys) {
    console_.WriteAt(2, 13, "> " + std::string(draft_.size(), '*'), 3);
  }
}

void TuiApp::DrawProviders() {
  console_.WriteAt(2, 3, Text("menuProviders"), 5);
  HttpClient httpClient;
  ProviderHub providers(keys_, httpClient, settings_);
  auto list = providers.ListProviders();
  for (int index = 0; index < static_cast<int>(list.size()) && index < 10; ++index) {
    std::string line = list[index].displayName + "  [" + list[index].costLevel + "]  " + list[index].notes;
    console_.WriteAt(2, 5 + index, ClipText(line, console_.Width() - 4), 0);
  }
}

void TuiApp::DrawCache() {
  console_.WriteAt(2, 3, Text("menuCache"), 5);
  console_.WriteAt(2, 5, Text("cacheCount") + ": " + std::to_string(cache_.CountCues()), 0);
  std::vector<std::string> rows = {Text("cacheOn"), Text("cacheOff"), Text("cacheClear")};
  for (int index = 0; index < 3; ++index) {
    console_.WriteAt(2, 7 + index, (index == field_ ? "> " : "  ") + rows[index], index == field_ ? 1 : 0);
  }
}

void TuiApp::DrawTranslate() {
  console_.WriteAt(2, 3, Text("menuTranslate"), 5);
  console_.WriteAt(2, 4, Text("translateHint"), 2);
  console_.WriteAt(2, 6, "> " + draft_, 5);
  if (!resultText_.empty()) {
    console_.WriteAt(2, 8, ClipText(resultText_, console_.Width() - 4), 1);
  }
}

void TuiApp::DrawStyle() {
  const auto& overlay = settings_.Get().overlay;
  console_.WriteAt(2, 3, Text("menuStyle"), 5);
  console_.WriteAt(2, 4, settings_.Get().uiLang == "en" ? "Left/Right changes the value." : "左右键修改数值。", 2);
  console_.WriteAt(2, 6, std::string(field_ == 0 ? "> " : "  ") + Text("styleSize") + "    " + std::to_string(overlay.fontSize), field_ == 0 ? 1 : 0);
  console_.WriteAt(2, 7, std::string(field_ == 1 ? "> " : "  ") + Text("styleBottom") + "    " + std::to_string(overlay.bottomOffset), field_ == 1 ? 1 : 0);
}

void TuiApp::DrawReview() {
  console_.WriteAt(2, 3, Text("menuReview"), 5);
  auto recent = traceLog_.RecentTraceIds(8);
  if (recent.empty()) {
    console_.WriteAt(2, 5, Text("noTrace"), 2);
    return;
  }
  console_.WriteAt(2, 4, Text("reviewHint"), 2);
  for (int index = 0; index < static_cast<int>(recent.size()); ++index) {
    console_.WriteAt(2, 6 + index, (index == field_ ? "> " : "  ") + recent[index], index == field_ ? 1 : 0);
  }
  int lineY = 15;
  for (const auto& line : reviewLines_) {
    if (lineY >= console_.Height() - 3) break;
    console_.WriteAt(2, lineY, ClipText(line, console_.Width() - 4), 0);
    lineY += 1;
  }
}

void TuiApp::DrawLocalModel() {
  console_.WriteAt(2, 3, Text("menuLocal"), 5);
  console_.WriteAt(2, 4, Text("localHint"), 2);
  HttpClient httpClient;
  ProviderHub providers(keys_, httpClient, settings_);
  bool available = providers.LocalLlmAvailable();
  console_.WriteAt(2, 6, settings_.Get().localLlmUrl, 0);
  console_.WriteAt(2, 7, available ? Text("on") : Text("off"), available ? 4 : 3);
  if (available) {
    console_.WriteAt(2, 8, providers.LocalLlmModel(), 1);
  }
  console_.WriteAt(2, 10, field_ == 0 ? "> DeepSeek" : "  DeepSeek", field_ == 0 ? 1 : 0);
  console_.WriteAt(2, 11, field_ == 1 ? "> " + Text("menuLocal") : "  " + Text("menuLocal"), field_ == 1 ? 1 : 0);
}

void TuiApp::DrawHelp() {
  console_.WriteAt(2, 3, Text("helpTitle"), 5);
  console_.WriteAt(2, 5, ClipText(Text("helpBody"), console_.Width() - 4), 0);
  console_.WriteAt(2, 7, Text("footer"), 2);
}

void TuiApp::Draw() {
  console_.Clear();
  DrawHeader();
  if (screen_ == ScreenHome) DrawHome();
  else if (screen_ == ScreenEngine) DrawEngine();
  else if (screen_ == ScreenKeys) DrawKeys();
  else if (screen_ == ScreenProviders) DrawProviders();
  else if (screen_ == ScreenCache) DrawCache();
  else if (screen_ == ScreenTranslate) DrawTranslate();
  else if (screen_ == ScreenStyle) DrawStyle();
  else if (screen_ == ScreenReview) DrawReview();
  else if (screen_ == ScreenLocalModel) DrawLocalModel();
  else DrawHelp();
  DrawFooter();
}

void TuiApp::ChangeField(int delta) {
  auto& settings = settings_.Get();
  auto cycleLang = [&](std::string& value, bool allowAuto) {
    std::vector<std::string> items = allowAuto ? std::vector<std::string>{"auto", "zh", "en", "ja"} : std::vector<std::string>{"zh", "en", "ja"};
    int index = 0;
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
      if (items[i] == value) index = i;
    }
    index = (index + delta + static_cast<int>(items.size())) % static_cast<int>(items.size());
    value = items[index];
  };
  auto cycleEngine = [&](std::string& value) {
    std::vector<std::string> items = {"deepseek", "local", "demo"};
    int index = 0;
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
      if (items[i] == value) index = i;
    }
    index = (index + delta + 3) % 3;
    value = items[index];
    if (value != "local") {
      settings.openMode = false;
    }
  };
  if (screen_ == ScreenEngine) {
    if (field_ == 0) cycleLang(settings.targetLang, false);
    else if (field_ == 1) cycleLang(settings.sourceLang, true);
    else if (field_ == 2) cycleEngine(settings.asrProvider);
    else if (field_ == 3) cycleEngine(settings.translateProvider);
    else if (field_ == 4) cycleEngine(settings.mangaProvider);
    else if (field_ == 5) settings.openMode = !settings.openMode;
    else if (field_ == 6) settings.openDict = !settings.openDict;
    settings_.Save();
  } else if (screen_ == ScreenStyle) {
    if (field_ == 0) settings.overlay.fontSize += delta;
    if (field_ == 1) settings.overlay.bottomOffset += delta;
    if (settings.overlay.fontSize < 12) settings.overlay.fontSize = 12;
    if (settings.overlay.bottomOffset < 0) settings.overlay.bottomOffset = 0;
    settings_.Save();
  }
}

void TuiApp::SubmitDraft() {
  if (screen_ == ScreenTranslate) {
    if (draft_.empty()) return;
    auto cue = engine_.TranslateText(draft_, settings_.Get().sourceLang);
    resultText_ = cue.translatedText;
    notice_ = settings_.Get().uiLang == "en" ? "Translation finished." : settings_.Get().uiLang == "ja" ? "翻訳が終わりました。" : "翻译已完成。";
    return;
  }
  if (screen_ == ScreenKeys) {
    static const char* providers[] = {"deepseek", "kimi", "gemini", "openai", "claude", "aliyun"};
    keys_.SetKey(providers[field_], draft_);
    keys_.Save();
    draft_.clear();
    notice_ = Text("saved");
  }
}

void TuiApp::OpenSelected() {
  if (screen_ == ScreenHome) {
    screen_ = HOME_SCREENS[selected_];
    field_ = 0;
    draft_.clear();
    resultText_.clear();
    reviewLines_.clear();
    notice_.clear();
    return;
  }
  if (screen_ == ScreenCache) {
    if (field_ == 0) settings_.Get().cacheEnabled = 1;
    if (field_ == 1) settings_.Get().cacheEnabled = 0;
    if (field_ == 2) cache_.ClearAll();
    settings_.Save();
    notice_ = Text("saved");
    return;
  }
  if (screen_ == ScreenReview) {
    auto recent = traceLog_.RecentTraceIds(8);
    if (field_ >= 0 && field_ < static_cast<int>(recent.size())) {
      reviewLines_.clear();
      for (const auto& event : traceLog_.Load(recent[field_])) {
        reviewLines_.push_back(event.stage + "  " + event.result + "  " + event.message);
      }
    }
    return;
  }
  if (screen_ == ScreenLocalModel) {
    if (field_ == 0) {
      settings_.Get().translateProvider = "deepseek";
      settings_.Get().mangaProvider = "deepseek";
      settings_.Get().openMode = false;
      settings_.Save();
      notice_ = Text("saved");
    } else {
      HttpClient httpClient;
      ProviderHub providers(keys_, httpClient, settings_);
      if (!providers.LocalLlmAvailable()) {
        notice_ = Text("localHint");
      } else {
        settings_.Get().translateProvider = "local";
        settings_.Get().mangaProvider = "local";
        settings_.Save();
        notice_ = Text("saved");
      }
    }
    return;
  }
  if (screen_ == ScreenEngine || screen_ == ScreenStyle) {
    ChangeField(1);
    return;
  }
  if (screen_ == ScreenKeys || screen_ == ScreenTranslate) {
    SubmitDraft();
  }
}

void TuiApp::HandleKey(const TuiKey& key) {
  bool typing = screen_ == ScreenTranslate || (screen_ == ScreenKeys && !draft_.empty()) || (screen_ == ScreenKeys && key.kind == TuiKeyKind::Enter);
  if (screen_ == ScreenKeys && key.kind == TuiKeyKind::Char) {
    typing = true;
  }
  if (key.kind == TuiKeyKind::Quit && !typing) {
    screen_ = -1;
    return;
  }
  if (key.kind == TuiKeyKind::Help && !typing) {
    screen_ = ScreenHelp;
    return;
  }
  if (key.kind == TuiKeyKind::Copy && !typing) {
    if (console_.CopyText(TokenText())) {
      notice_ = Text("copied");
    }
    return;
  }
  if (key.kind == TuiKeyKind::Escape) {
    if (screen_ == ScreenHome) {
      screen_ = -1;
    } else {
      screen_ = ScreenHome;
      draft_.clear();
      notice_.clear();
    }
    return;
  }
  if (key.kind == TuiKeyKind::Backspace && !draft_.empty()) {
    draft_.pop_back();
    while (!draft_.empty() && (static_cast<unsigned char>(draft_.back()) & 0xC0) == 0x80) {
      draft_.pop_back();
    }
    return;
  }
  if (key.kind == TuiKeyKind::Char && (screen_ == ScreenTranslate || screen_ == ScreenKeys)) {
    draft_ += WideToUtf8(key.ch);
    return;
  }
  if (key.kind == TuiKeyKind::Up) {
    if (screen_ == ScreenHome) selected_ = (selected_ + HOME_COUNT - 1) % HOME_COUNT;
    else if (field_ > 0) field_ -= 1;
    return;
  }
  if (key.kind == TuiKeyKind::Down) {
    if (screen_ == ScreenHome) selected_ = (selected_ + 1) % HOME_COUNT;
    else {
      int limit = 0;
      if (screen_ == ScreenEngine) limit = 6;
      else if (screen_ == ScreenKeys) limit = 5;
      else if (screen_ == ScreenCache) limit = 2;
      else if (screen_ == ScreenStyle) limit = 1;
      else if (screen_ == ScreenLocalModel) limit = 1;
      else if (screen_ == ScreenReview) limit = 7;
      if (field_ < limit) field_ += 1;
    }
    return;
  }
  if (key.kind == TuiKeyKind::Left) {
    ChangeField(-1);
    return;
  }
  if (key.kind == TuiKeyKind::Right) {
    ChangeField(1);
    return;
  }
  if (key.kind == TuiKeyKind::Enter) {
    OpenSelected();
  }
}

void TuiApp::AskCacheFirstTime() {
  if (settings_.Get().cacheEnabled != -1) {
    return;
  }
  notice_ = Text("cacheAsk");
  Draw();
  while (true) {
    TuiKey key = console_.ReadKey(200);
    if (key.kind == TuiKeyKind::Char && (key.ch == L'y' || key.ch == L'Y')) {
      settings_.Get().cacheEnabled = 1;
      settings_.Save();
      break;
    }
    if (key.kind == TuiKeyKind::Char && (key.ch == L'n' || key.ch == L'N')) {
      settings_.Get().cacheEnabled = 0;
      settings_.Save();
      break;
    }
    if (key.kind == TuiKeyKind::Quit || key.kind == TuiKeyKind::Escape) {
      settings_.Get().cacheEnabled = 0;
      settings_.Save();
      break;
    }
  }
  notice_.clear();
}

int TuiApp::Run() {
  if (!console_.Start()) {
    return 1;
  }
  AskCacheFirstTime();
  while (screen_ >= 0) {
    Draw();
    TuiKey key = console_.ReadKey(250);
    if (key.kind != TuiKeyKind::None) {
      HandleKey(key);
    }
  }
  console_.Stop();
  return 0;
}
