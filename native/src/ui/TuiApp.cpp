#include "TuiApp.h"

#include "HttpClient.h"
#include "Providers.h"

#include <iostream>
#include <string>

TuiApp::TuiApp(
    SettingsStore& settings,
    KeyStore& keys,
    CacheStore& cache,
    Engine& engine,
    LocalServer& server,
    TraceLog& traceLog)
    : settings_(settings), keys_(keys), cache_(cache), engine_(engine), server_(server), traceLog_(traceLog) {}

void TuiApp::PrintBanner() const {
  std::cout << "========================================\n";
  std::cout << " LiveSub 实时字幕 / 漫画翻译\n";
  std::cout << " 本机服务: http://127.0.0.1:" << server_.Port() << "\n";
  std::cout << " 插件令牌已保存在本机，不会发给网页\n";
  std::cout << "========================================\n";
}

void TuiApp::PrintMenu() const {
  const auto& settings = settings_.Get();
  std::cout << "\n当前目标语言: " << settings.targetLang
            << " | 识别: " << settings.asrProvider
            << " | 翻译: " << settings.translateProvider
            << " | 漫画: " << settings.mangaProvider
            << " | 缓存: " << (settings.cacheEnabled == 1 ? "开" : settings.cacheEnabled == 0 ? "关" : "未选择")
            << " | 宽松模式: " << (settings.openMode ? "开" : "关")
            << " | 词典: " << (settings.openDict ? "开" : "关")
            << "\n";
  std::cout << "1) 修改语言和引擎\n";
  std::cout << "2) 填写 API 密钥\n";
  std::cout << "3) 查看服务商和费用说明\n";
  std::cout << "4) 缓存管理\n";
  std::cout << "5) 演示翻译一句\n";
  std::cout << "6) 字幕样式\n";
  std::cout << "7) 按运行编号复查\n";
  std::cout << "8) 切换宽松模式\n";
  std::cout << "9) 切换内置词典\n";
  std::cout << "10) 本地大模型\n";
  std::cout << "0) 退出\n";
  std::cout << "请选择: ";
}

void TuiApp::AskCacheFirstTime() {
  if (settings_.Get().cacheEnabled != -1) {
    return;
  }
  std::cout << "是否开启本地字幕/漫画缓存？开启后重看可节省识别和翻译费用。\n";
  std::cout << "缓存只保存在这台电脑。输入 y 开启，n 关闭: ";
  std::string answer;
  std::getline(std::cin, answer);
  settings_.Get().cacheEnabled = (answer == "y" || answer == "Y") ? 1 : 0;
  settings_.Save();
}

void TuiApp::ShowProviders() const {
  std::cout << "\n服务商说明（费用会变化，仅供参考）:\n";
  HttpClient httpClient;
  ProviderHub providers(keys_, httpClient, settings_);
  for (const auto& item : providers.ListProviders()) {
    std::cout << "- " << item.displayName << " [" << item.costLevel << "] " << item.notes << "\n";
  }
}

void TuiApp::EditKeys() {
  std::cout << "可填写: deepseek / kimi / gemini / openai / claude / aliyun\n";
  std::cout << "服务商 id: ";
  std::string provider;
  std::getline(std::cin, provider);
  std::cout << "API 密钥（留空则清除）: ";
  std::string key;
  std::getline(std::cin, key);
  keys_.SetKey(provider, key);
  keys_.Save();
  std::cout << "已保存到本机加密存储。\n";
}

void TuiApp::EditSettings() {
  auto& settings = settings_.Get();
  std::cout << "目标语言 zh/en/ja [" << settings.targetLang << "]: ";
  std::string value;
  std::getline(std::cin, value);
  if (!value.empty()) settings.targetLang = value;
  std::cout << "源语言 auto/zh/en/ja [" << settings.sourceLang << "]: ";
  std::getline(std::cin, value);
  if (!value.empty()) settings.sourceLang = value;
  std::cout << "识别引擎 [" << settings.asrProvider << "]: ";
  std::getline(std::cin, value);
  if (!value.empty()) settings.asrProvider = value;
  std::cout << "翻译引擎 [" << settings.translateProvider << "]: ";
  std::getline(std::cin, value);
  if (!value.empty()) settings.translateProvider = value;
  std::cout << "漫画引擎 [" << settings.mangaProvider << "]: ";
  std::getline(std::cin, value);
  if (!value.empty()) settings.mangaProvider = value;
  std::cout << "时效 fast/balanced/accurate [" << settings.timingMode << "]: ";
  std::getline(std::cin, value);
  if (!value.empty()) settings.timingMode = value;
  std::cout << "字幕 translation/bilingual [" << settings.subtitleMode << "]: ";
  std::getline(std::cin, value);
  if (!value.empty()) settings.subtitleMode = value;
  settings_.Save();
  std::cout << "设置已保存。\n";
}

void TuiApp::ManageCache() {
  std::cout << "当前缓存字幕条数: " << cache_.CountCues() << "\n";
  std::cout << "1) 开启缓存  2) 关闭缓存  3) 清空缓存  4) 切换“发现缓存时先询问”\n";
  std::string value;
  std::getline(std::cin, value);
  if (value == "1") settings_.Get().cacheEnabled = 1;
  if (value == "2") settings_.Get().cacheEnabled = 0;
  if (value == "3") cache_.ClearAll();
  if (value == "4") settings_.Get().cacheAskOnHit = !settings_.Get().cacheAskOnHit;
  settings_.Save();
}

void TuiApp::RunDemoTranslate() {
  std::cout << "输入原文: ";
  std::string text;
  std::getline(std::cin, text);
  auto cue = engine_.TranslateText(text, settings_.Get().sourceLang);
  std::cout << "译文: " << cue.translatedText << "\n";
  auto recent = traceLog_.RecentTraceIds(1);
  if (!recent.empty()) {
    std::cout << "这次运行编号: " << recent.back() << "\n";
    std::cout << "如需核对，可在菜单 7 按这个编号复查。\n";
  }
}

void TuiApp::ReviewTrace() {
  auto recent = traceLog_.RecentTraceIds(10);
  if (recent.empty()) {
    std::cout << "还没有可复查的运行记录。你可以先处理一次字幕或翻译，再回来查看。\n";
    return;
  }
  std::cout << "最近的运行编号:\n";
  for (const auto& id : recent) {
    std::cout << "- " << id << "\n";
  }
  std::cout << "输入要复查的运行编号，直接回车则查看最近一次: ";
  std::string traceId;
  std::getline(std::cin, traceId);
  if (traceId.empty()) {
    traceId = recent.back();
  }
  auto events = traceLog_.Load(traceId);
  if (events.empty()) {
    std::cout << "没有找到这次运行记录。你可以换一个运行编号再查。\n";
    return;
  }
  std::cout << "复查结果（只用于核对，不会改缓存）:\n";
  for (const auto& event : events) {
    std::cout << event.time << " | " << event.level << " | " << event.stage << " | " << event.result
              << " | " << event.message << "\n";
  }
}

int TuiApp::Run() {
  PrintBanner();
  AskCacheFirstTime();
  while (true) {
    PrintMenu();
    std::string choice;
    if (!std::getline(std::cin, choice)) {
      break;
    }
    if (choice == "0") break;
    if (choice == "1") EditSettings();
    else if (choice == "2") EditKeys();
    else if (choice == "3") ShowProviders();
    else if (choice == "4") ManageCache();
    else if (choice == "5") RunDemoTranslate();
    else if (choice == "7") ReviewTrace();
    else if (choice == "8") {
      settings_.Get().openMode = !settings_.Get().openMode;
      settings_.Save();
      if (settings_.Get().openMode) {
        std::cout << "宽松模式已开启。之后漫画和翻译只使用 OCR 与机器翻译。\n";
      } else {
        std::cout << "宽松模式已关闭。之后恢复原来的看图和大模型翻译。\n";
      }
    }
    else if (choice == "10") {
      HttpClient httpClient;
      ProviderHub providers(keys_, httpClient, settings_);
      bool available = providers.LocalLlmAvailable();
      std::cout << "本地大模型是可选项，默认不安装。\n";
      std::cout << "当前接口: " << settings_.Get().localLlmUrl << "\n";
      std::cout << "当前状态: " << (available ? "已检测到本机模型服务" : "未检测到本机模型服务") << "\n";
      if (available) {
        std::cout << "当前模型: " << providers.LocalLlmModel() << "\n";
      } else {
        std::cout << "如果电脑带得动，可先运行 scripts/setup-local-llm.ps1 准备接口和模型。\n";
      }
      std::cout << "1) 翻译和漫画改用本地大模型  2) 改回 DeepSeek  3) 填写模型名  直接回车返回: ";
      std::string action;
      std::getline(std::cin, action);
      if (action == "1") {
        if (!available) {
          std::cout << "还没有检测到本地大模型。当前引擎没有改动，你可以先准备本机模型服务。\n";
        } else {
          settings_.Get().translateProvider = "local";
          settings_.Get().mangaProvider = "local";
          if (settings_.Get().localLlmModel.empty()) {
            settings_.Get().localLlmModel = providers.LocalLlmModel();
          }
          settings_.Save();
          std::cout << "已改用本地大模型。宽松模式开启时，仍只走 OCR 和机器翻译。\n";
        }
      } else if (action == "2") {
        settings_.Get().translateProvider = "deepseek";
        settings_.Get().mangaProvider = "deepseek";
        settings_.Save();
        std::cout << "已改回 DeepSeek。\n";
      } else if (action == "3") {
        std::cout << "模型名 [" << settings_.Get().localLlmModel << "]: ";
        std::string model;
        std::getline(std::cin, model);
        if (!model.empty()) {
          settings_.Get().localLlmModel = model;
          settings_.Save();
          std::cout << "本地模型名已保存。\n";
        }
      }
    }
    else if (choice == "9") {
      settings_.Get().openDict = !settings_.Get().openDict;
      settings_.Save();
      if (settings_.Get().openDict) {
        std::cout << "内置词典已开启。常见短句会先查词典，再交给机器翻译。\n";
      } else {
        std::cout << "内置词典已关闭。之后只使用轻量机器翻译。\n";
      }
    }
    else if (choice == "6") {
      auto& overlay = settings_.Get().overlay;
      std::cout << "字号 [" << overlay.fontSize << "]: ";
      std::string value;
      std::getline(std::cin, value);
      if (!value.empty()) overlay.fontSize = std::stoi(value);
      std::cout << "字体颜色 [" << overlay.fontColor << "]: ";
      std::getline(std::cin, value);
      if (!value.empty()) overlay.fontColor = value;
      std::cout << "描边颜色 [" << overlay.outlineColor << "]: ";
      std::getline(std::cin, value);
      if (!value.empty()) overlay.outlineColor = value;
      std::cout << "底部偏移 [" << overlay.bottomOffset << "]: ";
      std::getline(std::cin, value);
      if (!value.empty()) overlay.bottomOffset = std::stoi(value);
      settings_.Save();
    }
  }
  return 0;
}
