#include "GuiApp.h"

#include "AppPaths.h"
#include "HttpClient.h"
#include "Providers.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <string>

static QString U8(const std::string& text) {
  return QString::fromUtf8(text.c_str());
}

static std::string U8s(const QString& text) {
  return text.toUtf8().toStdString();
}

static QString StyleSheet() {
  return QStringLiteral(
      "QMainWindow, QWidget#root { background: #f4f6f8; color: #1c2128; font-family: 'Microsoft YaHei UI'; font-size: 14px; }"
      "QListWidget { background: #eef2f6; border: none; padding: 16px 10px; outline: none; }"
      "QListWidget::item { color: #1c2128; padding: 10px 12px; margin: 2px 0; border-radius: 8px; }"
      "QListWidget::item:selected { background: #2563eb; color: white; }"
      "QListWidget::item:hover { background: #e5edf7; color: #1c2128; }"
      "QLabel#title { font-size: 24px; font-weight: 600; }"
      "QLabel#hint { color: #5c6773; }"
      "QFrame#card { background: white; border: 1px solid #e5e7eb; border-radius: 12px; }"
      "QLabel#cardTitle { font-size: 15px; font-weight: 600; }"
      "QLabel#cardHint { color: #667085; font-size: 12px; }"
      "QComboBox, QLineEdit, QPlainTextEdit { background: white; border: 1px solid #d0d7de; border-radius: 8px; padding: 6px 8px; min-height: 28px; }"
      "QPushButton { background: #2563eb; color: white; border: none; border-radius: 8px; padding: 8px 14px; }"
      "QPushButton:hover { background: #1d4ed8; }"
      "QPushButton#secondary { background: #eef2f6; color: #1c2128; }"
      "QCheckBox { spacing: 8px; }");
}

static QFrame* MakeCard(const QString& title, const QString& hint, QWidget* control) {
  auto* card = new QFrame();
  card->setObjectName("card");
  auto* layout = new QHBoxLayout(card);
  layout->setContentsMargins(16, 14, 16, 14);
  auto* text = new QVBoxLayout();
  auto* titleLabel = new QLabel(title);
  titleLabel->setObjectName("cardTitle");
  auto* hintLabel = new QLabel(hint);
  hintLabel->setObjectName("cardHint");
  hintLabel->setWordWrap(true);
  hintLabel->setTextFormat(Qt::RichText);
  text->addWidget(titleLabel);
  text->addWidget(hintLabel);
  layout->addLayout(text, 1);
  if (control) {
    layout->addWidget(control, 0, Qt::AlignRight | Qt::AlignVCenter);
  }
  return card;
}

static QString ExtensionDir() {
  QString installed = QDir::cleanPath(QFileInfo(U8(JoinPath(JoinPath(GetExeDir(), ".."), "extension"))).absoluteFilePath());
  if (FileExists(JoinPath(U8s(installed), "manifest.json"))) {
    return installed;
  }
  QString fromBuild = QDir::cleanPath(QFileInfo(U8(JoinPath(JoinPath(JoinPath(GetExeDir(), ".."), ".."), "extension"))).absoluteFilePath());
  if (FileExists(JoinPath(U8s(fromBuild), "manifest.json"))) {
    return fromBuild;
  }
  return installed;
}

GuiApp::GuiApp(
    SettingsStore& settings,
    KeyStore& keys,
    CacheStore& cache,
    Engine& engine,
    LocalServer& server,
    TraceLog& traceLog)
    : settings_(settings), keys_(keys), cache_(cache), engine_(engine), server_(server), traceLog_(traceLog) {}

int GuiApp::Run() {
  int argc = 0;
  QApplication app(argc, nullptr);
  app.setStyleSheet(StyleSheet());

  QMainWindow window;
  window.setWindowTitle("LiveSub");
  window.resize(1080, 720);

  auto* root = new QWidget();
  root->setObjectName("root");
  auto* rootLayout = new QHBoxLayout(root);
  rootLayout->setContentsMargins(0, 0, 0, 0);
  rootLayout->setSpacing(0);

  auto* nav = new QListWidget();
  nav->setFixedWidth(220);
  const QStringList items = {
      "首页", "语言和引擎", "API 密钥", "试译一句", "缓存", "字幕样式", "运行复查", "服务商说明", "本地大模型"};
  nav->addItems(items);
  nav->setCurrentRow(0);
  for (int index = 0; index < nav->count(); ++index) {
    nav->item(index)->setForeground(QColor("#1c2128"));
  }
  nav->item(0)->setForeground(Qt::white);

  auto* pages = new QStackedWidget();
  auto* pageLayoutHost = new QWidget();
  auto* pageLayout = new QVBoxLayout(pageLayoutHost);
  pageLayout->setContentsMargins(28, 24, 28, 24);
  pageLayout->addWidget(pages);

  auto makePage = []() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    return page;
  };

  auto* home = makePage();
  auto* homeLayout = qobject_cast<QVBoxLayout*>(home->layout());
  auto* homeTitle = new QLabel("LiveSub");
  homeTitle->setObjectName("title");
  auto* homeHint = new QLabel("本机服务已经启动。浏览器加载插件后，把端口和令牌填进插件。");
  homeHint->setObjectName("hint");
  homeHint->setTextFormat(Qt::RichText);
  homeLayout->addWidget(homeTitle);
  homeLayout->addWidget(homeHint);
  homeLayout->addWidget(MakeCard("服务状态", "当前窗口打开时，本机服务会一起运行。", new QLabel("运行中  ·  端口 " + QString::number(server_.Port()))));
  auto* copyButton = new QPushButton("复制令牌");
  homeLayout->addWidget(MakeCard("本机令牌", "令牌只保存在这台电脑。<br>" + U8(JoinPath(GetAppDataDir(), "token.txt")), copyButton));
  auto* openButton = new QPushButton("打开目录");
  openButton->setObjectName("secondary");
  homeLayout->addWidget(MakeCard("插件目录", U8(U8s(ExtensionDir())), openButton));
  homeLayout->addStretch();
  pages->addWidget(home);

  auto* enginePage = makePage();
  auto* engineLayout = qobject_cast<QVBoxLayout*>(enginePage->layout());
  auto* engineTitle = new QLabel("语言和引擎");
  engineTitle->setObjectName("title");
  engineLayout->addWidget(engineTitle);
  auto* engineHint = new QLabel("改完后会立即保存。选择 DeepSeek 时，翻译会走 DeepSeek。");
  engineHint->setObjectName("hint");
  engineLayout->addWidget(engineHint);

  auto makeCombo = [](const QStringList& labels) {
    auto* combo = new QComboBox();
    combo->addItems(labels);
    combo->setFixedWidth(180);
    return combo;
  };
  auto* targetCombo = makeCombo({"中文", "英语", "日语"});
  auto* sourceCombo = makeCombo({"自动", "中文", "英语", "日语"});
  auto* asrCombo = makeCombo({"DeepSeek", "本地大模型", "演示模式"});
  auto* translateCombo = makeCombo({"DeepSeek", "本地大模型", "演示模式"});
  auto* mangaCombo = makeCombo({"DeepSeek", "本地大模型", "演示模式"});
  auto* openModeBox = new QCheckBox("开启");
  auto* openDictBox = new QCheckBox("开启");
  engineLayout->addWidget(MakeCard("目标语言", "字幕和漫画译文使用的语言。", targetCombo));
  engineLayout->addWidget(MakeCard("源语言", "原文语言。自动会按文字判断。", sourceCombo));
  engineLayout->addWidget(MakeCard("识别引擎", "视频语音识别使用的服务。", asrCombo));
  engineLayout->addWidget(MakeCard("翻译引擎", "文本翻译使用的服务。", translateCombo));
  engineLayout->addWidget(MakeCard("漫画引擎", "漫画识别和翻译使用的服务。", mangaCombo));
  engineLayout->addWidget(MakeCard("宽松模式", "开启后只使用本地 OCR 和机器翻译。", openModeBox));
  engineLayout->addWidget(MakeCard("内置词典", "常见短句先查词典，再交给机器翻译。", openDictBox));
  engineLayout->addStretch();
  pages->addWidget(enginePage);

  auto langIndex = [](const std::string& code, bool allowAuto) {
    if (allowAuto && code == "auto") return 0;
    int offset = allowAuto ? 1 : 0;
    if (code == "zh") return offset;
    if (code == "en") return offset + 1;
    if (code == "ja") return offset + 2;
    return 0;
  };
  auto engineIndex = [](const std::string& code) {
    if (code == "local") return 1;
    if (code == "demo") return 2;
    return 0;
  };
  auto engineCode = [](int index) {
    if (index == 1) return std::string("local");
    if (index == 2) return std::string("demo");
    return std::string("deepseek");
  };
  auto langCode = [](int index, bool allowAuto) {
    if (allowAuto) {
      if (index == 0) return std::string("auto");
      index -= 1;
    }
    if (index == 1) return std::string("en");
    if (index == 2) return std::string("ja");
    return std::string("zh");
  };

  const auto& current = settings_.Get();
  targetCombo->setCurrentIndex(langIndex(current.targetLang, false));
  sourceCombo->setCurrentIndex(langIndex(current.sourceLang, true));
  asrCombo->setCurrentIndex(engineIndex(current.asrProvider));
  translateCombo->setCurrentIndex(engineIndex(current.translateProvider));
  mangaCombo->setCurrentIndex(engineIndex(current.mangaProvider));
  openModeBox->setChecked(current.openMode);
  openDictBox->setChecked(current.openDict);

  auto saveEngine = [&]() {
    auto& settings = settings_.Get();
    settings.targetLang = langCode(targetCombo->currentIndex(), false);
    settings.sourceLang = langCode(sourceCombo->currentIndex(), true);
    settings.asrProvider = engineCode(asrCombo->currentIndex());
    settings.translateProvider = engineCode(translateCombo->currentIndex());
    settings.mangaProvider = engineCode(mangaCombo->currentIndex());
    settings.openMode = openModeBox->isChecked();
    settings.openDict = openDictBox->isChecked();
    settings_.Save();
  };
  QObject::connect(targetCombo, &QComboBox::currentIndexChanged, &window, saveEngine);
  QObject::connect(sourceCombo, &QComboBox::currentIndexChanged, &window, saveEngine);
  QObject::connect(asrCombo, &QComboBox::currentIndexChanged, &window, saveEngine);
  QObject::connect(translateCombo, &QComboBox::currentIndexChanged, &window, [&](int index) {
    if (engineCode(index) == "deepseek") {
      openModeBox->setChecked(false);
    }
    saveEngine();
  });
  QObject::connect(mangaCombo, &QComboBox::currentIndexChanged, &window, saveEngine);
  QObject::connect(openModeBox, &QCheckBox::toggled, &window, saveEngine);
  QObject::connect(openDictBox, &QCheckBox::toggled, &window, saveEngine);

  auto* keyPage = makePage();
  auto* keyLayout = qobject_cast<QVBoxLayout*>(keyPage->layout());
  auto* keyTitle = new QLabel("API 密钥");
  keyTitle->setObjectName("title");
  keyLayout->addWidget(keyTitle);
  auto* keyHint = new QLabel("密钥只保存在这台电脑，不会发给网页。");
  keyHint->setObjectName("hint");
  keyLayout->addWidget(keyHint);
  auto* keyProvider = makeCombo({"deepseek", "kimi", "gemini", "openai", "claude", "aliyun"});
  auto* keyEdit = new QLineEdit();
  keyEdit->setEchoMode(QLineEdit::Password);
  keyEdit->setPlaceholderText("输入密钥");
  keyEdit->setFixedWidth(260);
  auto* keySave = new QPushButton("保存");
  keyLayout->addWidget(MakeCard("服务商", "选择要填写密钥的服务。", keyProvider));
  keyLayout->addWidget(MakeCard("密钥", keys_.HasKey("deepseek") ? "DeepSeek 已保存密钥。" : "还没有保存 DeepSeek 密钥。", keyEdit));
  keyLayout->addWidget(keySave, 0, Qt::AlignLeft);
  keyLayout->addStretch();
  pages->addWidget(keyPage);
  QObject::connect(keySave, &QPushButton::clicked, &window, [&]() {
    keys_.SetKey(U8s(keyProvider->currentText()), U8s(keyEdit->text()));
    keys_.Save();
    keyEdit->clear();
    QMessageBox::information(&window, "LiveSub", "密钥已保存到本机。");
  });

  auto* translatePage = makePage();
  auto* translateLayout = qobject_cast<QVBoxLayout*>(translatePage->layout());
  auto* translateTitle = new QLabel("试译一句");
  translateTitle->setObjectName("title");
  translateLayout->addWidget(translateTitle);
  auto* input = new QPlainTextEdit();
  input->setPlaceholderText("输入要翻译的句子");
  auto* result = new QPlainTextEdit();
  result->setReadOnly(true);
  result->setPlaceholderText("译文会显示在这里");
  auto* translateButton = new QPushButton("翻译");
  translateLayout->addWidget(input);
  translateLayout->addWidget(translateButton, 0, Qt::AlignLeft);
  translateLayout->addWidget(result);
  pages->addWidget(translatePage);
  QObject::connect(translateButton, &QPushButton::clicked, &window, [&]() {
    QString text = input->toPlainText().trimmed();
    if (text.isEmpty()) {
      return;
    }
    translateButton->setEnabled(false);
    translateButton->setText("正在翻译");
    QApplication::processEvents();
    auto cue = engine_.TranslateText(U8s(text), settings_.Get().sourceLang);
    result->setPlainText(U8(cue.translatedText));
    translateButton->setEnabled(true);
    translateButton->setText("翻译");
  });

  auto* cachePage = makePage();
  auto* cacheLayout = qobject_cast<QVBoxLayout*>(cachePage->layout());
  auto* cacheTitle = new QLabel("缓存");
  cacheTitle->setObjectName("title");
  cacheLayout->addWidget(cacheTitle);
  auto* cacheCount = new QLabel();
  auto refreshCache = [&]() {
    cacheCount->setText("已保存 " + QString::number(cache_.CountCues()) + " 条字幕");
  };
  refreshCache();
  auto* cacheToggle = new QCheckBox("开启");
  cacheToggle->setChecked(settings_.Get().cacheEnabled == 1);
  auto* cacheClear = new QPushButton("清空");
  cacheClear->setObjectName("secondary");
  cacheLayout->addWidget(MakeCard("本地缓存", "重看同一段内容时可以复用上次结果。", cacheToggle));
  cacheLayout->addWidget(MakeCard("缓存数量", "只统计本机保存的字幕。", cacheCount));
  cacheLayout->addWidget(cacheClear, 0, Qt::AlignLeft);
  cacheLayout->addStretch();
  pages->addWidget(cachePage);
  QObject::connect(cacheToggle, &QCheckBox::toggled, &window, [&](bool on) {
    settings_.Get().cacheEnabled = on ? 1 : 0;
    settings_.Save();
  });
  QObject::connect(cacheClear, &QPushButton::clicked, &window, [&]() {
    cache_.ClearAll();
    refreshCache();
  });

  auto* stylePage = makePage();
  auto* styleLayout = qobject_cast<QVBoxLayout*>(stylePage->layout());
  auto* styleTitle = new QLabel("字幕样式");
  styleTitle->setObjectName("title");
  styleLayout->addWidget(styleTitle);
  auto* fontSize = new QLineEdit(QString::number(settings_.Get().overlay.fontSize));
  auto* bottomOffset = new QLineEdit(QString::number(settings_.Get().overlay.bottomOffset));
  fontSize->setFixedWidth(120);
  bottomOffset->setFixedWidth(120);
  styleLayout->addWidget(MakeCard("字号", "叠加字幕的文字大小。", fontSize));
  styleLayout->addWidget(MakeCard("底部偏移", "字幕距离画面底部的距离。", bottomOffset));
  styleLayout->addStretch();
  pages->addWidget(stylePage);
  auto saveStyle = [&]() {
    settings_.Get().overlay.fontSize = fontSize->text().toInt();
    settings_.Get().overlay.bottomOffset = bottomOffset->text().toInt();
    settings_.Save();
  };
  QObject::connect(fontSize, &QLineEdit::editingFinished, &window, saveStyle);
  QObject::connect(bottomOffset, &QLineEdit::editingFinished, &window, saveStyle);

  auto* reviewPage = makePage();
  auto* reviewLayout = qobject_cast<QVBoxLayout*>(reviewPage->layout());
  auto* reviewTitle = new QLabel("运行复查");
  reviewTitle->setObjectName("title");
  reviewLayout->addWidget(reviewTitle);
  auto* reviewList = new QListWidget();
  auto* reviewDetail = new QPlainTextEdit();
  reviewDetail->setReadOnly(true);
  auto recent = traceLog_.RecentTraceIds(20);
  for (const auto& id : recent) {
    reviewList->addItem(U8(id));
  }
  if (recent.empty()) {
    reviewDetail->setPlainText("还没有可复查的运行记录。");
  }
  reviewLayout->addWidget(reviewList);
  reviewLayout->addWidget(reviewDetail);
  pages->addWidget(reviewPage);
  QObject::connect(reviewList, &QListWidget::currentRowChanged, &window, [&](int row) {
    auto ids = traceLog_.RecentTraceIds(20);
    if (row < 0 || row >= static_cast<int>(ids.size())) {
      return;
    }
    QString detail;
    for (const auto& event : traceLog_.Load(ids[row])) {
      detail += U8(event.stage + "  " + event.result + "  " + event.message + "\n");
    }
    reviewDetail->setPlainText(detail);
  });

  auto* providerPage = makePage();
  auto* providerLayout = qobject_cast<QVBoxLayout*>(providerPage->layout());
  auto* providerTitle = new QLabel("服务商说明");
  providerTitle->setObjectName("title");
  providerLayout->addWidget(providerTitle);
  HttpClient httpClient;
  ProviderHub providers(keys_, httpClient, settings_);
  for (const auto& item : providers.ListProviders()) {
    providerLayout->addWidget(MakeCard(U8(item.displayName), U8(item.notes), new QLabel(U8(item.costLevel))));
  }
  providerLayout->addStretch();
  pages->addWidget(providerPage);

  auto* localPage = makePage();
  auto* localLayout = qobject_cast<QVBoxLayout*>(localPage->layout());
  auto* localTitle = new QLabel("本地大模型");
  localTitle->setObjectName("title");
  localLayout->addWidget(localTitle);
  bool localAvailable = providers.LocalLlmAvailable();
  QString localText = localAvailable ? "已检测到本机模型服务" : "未检测到本机模型服务";
  if (localAvailable) {
    localText += "\n" + U8(providers.LocalLlmModel());
  }
  auto* useDeepSeek = new QPushButton("改用 DeepSeek");
  auto* useLocal = new QPushButton("改用本地大模型");
  useLocal->setObjectName("secondary");
  localLayout->addWidget(MakeCard("本机模型", "本地大模型是可选项，默认不安装。<br>" + U8(settings_.Get().localLlmUrl), new QLabel(localText)));
  localLayout->addWidget(useDeepSeek, 0, Qt::AlignLeft);
  localLayout->addWidget(useLocal, 0, Qt::AlignLeft);
  localLayout->addStretch();
  pages->addWidget(localPage);
  QObject::connect(useDeepSeek, &QPushButton::clicked, &window, [&]() {
    settings_.Get().translateProvider = "deepseek";
    settings_.Get().mangaProvider = "deepseek";
    settings_.Get().openMode = false;
    settings_.Save();
    translateCombo->setCurrentIndex(0);
    mangaCombo->setCurrentIndex(0);
    openModeBox->setChecked(false);
  });
  QObject::connect(useLocal, &QPushButton::clicked, &window, [&]() {
    if (!providers.LocalLlmAvailable()) {
      QMessageBox::information(&window, "LiveSub", "还没有检测到本地大模型。");
      return;
    }
    settings_.Get().translateProvider = "local";
    settings_.Get().mangaProvider = "local";
    settings_.Save();
  });

  QObject::connect(nav, &QListWidget::currentRowChanged, &window, [&](int row) {
    pages->setCurrentIndex(row);
    for (int index = 0; index < nav->count(); ++index) {
      nav->item(index)->setForeground(index == row ? QColor(Qt::white) : QColor("#1c2128"));
    }
  });
  QObject::connect(copyButton, &QPushButton::clicked, &window, [&]() {
    QApplication::clipboard()->setText(U8(ReadTextFile(JoinPath(GetAppDataDir(), "token.txt"))));
    QMessageBox::information(&window, "LiveSub", "令牌已复制。");
  });
  QObject::connect(openButton, &QPushButton::clicked, &window, [&]() {
    QDesktopServices::openUrl(QUrl::fromLocalFile(ExtensionDir()));
  });

  rootLayout->addWidget(nav);
  rootLayout->addWidget(pageLayoutHost, 1);
  window.setCentralWidget(root);
  window.show();
  return app.exec();
}
