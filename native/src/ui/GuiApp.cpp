#include "GuiApp.h"

#include "AppPaths.h"
#include "HttpClient.h"
#include "Providers.h"

#include <QApplication>
#include <QButtonGroup>
#include <QStyle>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QStackedWidget>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include <functional>
#include <string>
#include <vector>

static const int SIDEBAR_EXPANDED = 248;
static const int SIDEBAR_COLLAPSED = 72;
static const int PAGE_HOME = 0;
static const int PAGE_ENGINE = 1;
static const int PAGE_CLOUD = 2;
static const int PAGE_LOCAL = 3;
static const int PAGE_TRANSLATE = 4;
static const int PAGE_SETTINGS = 5;
static const int PAGE_HELP = 6;

static QString U8(const std::string& text) {
  return QString::fromUtf8(text.c_str());
}

static std::string U8s(const QString& text) {
  return text.toUtf8().toStdString();
}

static QString StyleSheet() {
  return QStringLiteral(
      "QMainWindow, QWidget#root { background: #f4f6f8; color: #1c2128; font-family: 'Microsoft YaHei UI'; font-size: 14px; }"
      "QWidget#sidebar { background: #eef2f6; }"
      "QLabel#brandTitle { font-size: 16px; font-weight: 600; }"
      "QLabel#groupLabel { color: #667085; font-size: 11px; font-weight: 600; padding: 10px 12px 4px 12px; }"
      "QPushButton#navItem { background: transparent; color: #1c2128; border: none; border-radius: 8px; text-align: left; padding: 8px 12px; }"
      "QPushButton#navItem:hover { background: #e5edf7; }"
      "QPushButton#navItem:checked { background: #2563eb; color: white; }"
      "QPushButton#navItem[indent=\"true\"] { padding-left: 28px; }"
      "QToolButton#collapseButton, QToolButton#iconButton { background: transparent; border: none; border-radius: 8px; padding: 6px; }"
      "QToolButton#collapseButton:hover, QToolButton#iconButton:hover { background: #e5edf7; }"
      "QWidget#topBar { background: #f4f6f8; }"
      "QLabel#pageTitle { font-size: 22px; font-weight: 600; }"
      "QLabel#hint { color: #5c6773; }"
      "QLabel#statusPill { background: #e8f1ff; color: #1d4ed8; border-radius: 10px; padding: 4px 10px; font-size: 12px; }"
      "QFrame#card { background: white; border: 1px solid #e5e7eb; border-radius: 12px; }"
      "QLabel#cardTitle { font-size: 15px; font-weight: 600; }"
      "QLabel#cardHint { color: #667085; font-size: 12px; }"
      "QLabel#keySaved { color: #047857; font-size: 12px; }"
      "QLabel#keyMissing { color: #b45309; font-size: 12px; }"
      "QComboBox, QLineEdit, QPlainTextEdit { background: white; border: 1px solid #d0d7de; border-radius: 8px; padding: 6px 8px; min-height: 28px; }"
      "QPushButton { background: #2563eb; color: white; border: none; border-radius: 8px; padding: 8px 14px; }"
      "QPushButton:hover { background: #1d4ed8; }"
      "QPushButton#secondary { background: #eef2f6; color: #1c2128; }"
      "QPushButton#secondary:hover { background: #e5edf7; }"
      "QCheckBox { spacing: 8px; }"
      "QScrollArea { border: none; background: transparent; }"
      "QScrollArea > QWidget > QWidget { background: transparent; }"
      "QFrame#divider { background: #e5e7eb; max-height: 1px; }");
}

static QString FindIconPath() {
  QString nextToExe = QDir(U8(GetExeDir())).filePath("LiveSub.ico");
  if (QFileInfo::exists(nextToExe)) {
    return nextToExe;
  }
  QString fromSource = QDir::cleanPath(QFileInfo(U8(JoinPath(JoinPath(GetExeDir(), ".."), "native/resources/LiveSub.ico"))).absoluteFilePath());
  if (QFileInfo::exists(fromSource)) {
    return fromSource;
  }
  return nextToExe;
}

static QString FindProviderIconPath(const QString& providerId) {
  const QStringList names = {providerId + ".png", providerId + ".ico"};
  const QStringList dirs = {
      QDir(U8(GetExeDir())).filePath("providers"),
      QDir::cleanPath(QFileInfo(U8(JoinPath(JoinPath(GetExeDir(), ".."), "native/resources/providers"))).absoluteFilePath()),
      QDir::cleanPath(QFileInfo(U8(JoinPath(JoinPath(JoinPath(GetExeDir(), ".."), ".."), "native/resources/providers"))).absoluteFilePath())};
  for (const QString& dir : dirs) {
    for (const QString& name : names) {
      QString path = QDir(dir).filePath(name);
      if (QFileInfo::exists(path)) {
        return path;
      }
    }
  }
  return QString();
}

static QPixmap LoadProviderPixmap(const QString& providerId, int size) {
  QString path = FindProviderIconPath(providerId);
  QPixmap pix;
  if (!path.isEmpty()) {
    pix = QIcon(path).pixmap(size, size);
  }
  if (pix.isNull()) {
    pix = QPixmap(size, size);
    pix.fill(Qt::transparent);
    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(QColor("#e8f1ff"));
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(QRectF(0, 0, size, size), 8, 8);
    painter.setPen(QColor("#1d4ed8"));
    painter.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, providerId.left(1).toUpper());
  }
  return pix;
}

static QLabel* MakeProviderIcon(const QString& providerId, int size) {
  auto* icon = new QLabel();
  icon->setFixedSize(size, size);
  icon->setPixmap(LoadProviderPixmap(providerId, size));
  icon->setScaledContents(true);
  return icon;
}

static QString ProviderSignupUrl(const std::string& providerId) {
  if (providerId == "deepseek") return "https://platform.deepseek.com/api_keys";
  if (providerId == "kimi") return "https://platform.kimi.com/console/api-keys";
  if (providerId == "gemini") return "https://aistudio.google.com/apikey";
  if (providerId == "openai") return "https://platform.openai.com/api-keys";
  if (providerId == "claude") return "https://platform.claude.com/settings/keys";
  if (providerId == "aliyun") return "https://bailian.console.aliyun.com/?tab=model#/api-key";
  return QString();
}

static QIcon MakeLineIcon(const QString& kind, const QColor& color) {
  QPixmap pix(36, 36);
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setRenderHint(QPainter::Antialiasing);
  QPen pen(color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
  painter.setPen(pen);
  painter.setBrush(Qt::NoBrush);
  if (kind == "home") {
    QPainterPath path;
    path.moveTo(8, 18);
    path.lineTo(18, 8);
    path.lineTo(28, 18);
    painter.drawPath(path);
    painter.drawRoundedRect(QRectF(11, 18, 14, 11), 1.5, 1.5);
  } else if (kind == "language") {
    painter.drawRoundedRect(QRectF(8, 9, 20, 18), 3, 3);
    painter.drawLine(QPointF(12, 15), QPointF(24, 15));
    painter.drawLine(QPointF(12, 20), QPointF(20, 20));
  } else if (kind == "cloud") {
    painter.drawEllipse(QRectF(9, 16, 10, 10));
    painter.drawEllipse(QRectF(16, 12, 12, 12));
    painter.drawLine(QPointF(12, 26), QPointF(26, 26));
  } else if (kind == "local") {
    painter.drawRoundedRect(QRectF(9, 11, 18, 14), 2, 2);
    painter.drawLine(QPointF(14, 25), QPointF(14, 28));
    painter.drawLine(QPointF(22, 25), QPointF(22, 28));
    painter.drawLine(QPointF(12, 28), QPointF(24, 28));
  } else if (kind == "translate") {
    painter.drawLine(QPointF(10, 13), QPointF(22, 13));
    painter.drawLine(QPointF(18, 9), QPointF(22, 13));
    painter.drawLine(QPointF(18, 17), QPointF(22, 13));
    painter.drawLine(QPointF(26, 23), QPointF(14, 23));
    painter.drawLine(QPointF(18, 19), QPointF(14, 23));
    painter.drawLine(QPointF(18, 27), QPointF(14, 23));
  } else if (kind == "settings") {
    painter.drawEllipse(QRectF(13, 13, 10, 10));
    painter.drawEllipse(QRectF(8, 8, 20, 20));
  } else if (kind == "help") {
    painter.drawEllipse(QRectF(8, 8, 20, 20));
    painter.drawText(QRectF(8, 8, 20, 20), Qt::AlignCenter, "?");
  } else if (kind == "collapse") {
    painter.drawLine(QPointF(22, 10), QPointF(14, 18));
    painter.drawLine(QPointF(14, 18), QPointF(22, 26));
  } else if (kind == "expand") {
    painter.drawLine(QPointF(14, 10), QPointF(22, 18));
    painter.drawLine(QPointF(22, 18), QPointF(14, 26));
  }
  painter.end();
  return QIcon(pix);
}

static QFrame* MakeCard(const QString& title, const QString& hint, QWidget* control) {
  auto* card = new QFrame();
  card->setObjectName("card");
  auto* layout = new QHBoxLayout(card);
  layout->setContentsMargins(18, 16, 18, 16);
  layout->setSpacing(16);
  auto* text = new QVBoxLayout();
  text->setSpacing(4);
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

static QWidget* MakePage() {
  auto* page = new QWidget();
  auto* layout = new QVBoxLayout(page);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(12);
  return page;
}

static QScrollArea* MakeScroll(QWidget* page) {
  auto* scroll = new QScrollArea();
  scroll->setWidgetResizable(true);
  scroll->setFrameShape(QFrame::NoFrame);
  scroll->setWidget(page);
  return scroll;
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

static QString KeyStatusText(bool saved) {
  return saved ? "已保存密钥" : "还没有保存密钥";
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

  QString iconPath = FindIconPath();
  QIcon appIcon(iconPath);
  app.setWindowIcon(appIcon);

  QMainWindow window;
  window.setWindowTitle("LiveSub");
  window.setWindowIcon(appIcon);
  window.resize(1120, 760);
  window.setMinimumSize(900, 620);

  auto* root = new QWidget();
  root->setObjectName("root");
  auto* rootLayout = new QHBoxLayout(root);
  rootLayout->setContentsMargins(0, 0, 0, 0);
  rootLayout->setSpacing(0);

  auto* sidebar = new QWidget();
  sidebar->setObjectName("sidebar");
  sidebar->setFixedWidth(SIDEBAR_EXPANDED);
  auto* sidebarLayout = new QVBoxLayout(sidebar);
  sidebarLayout->setContentsMargins(12, 14, 12, 14);
  sidebarLayout->setSpacing(4);

  auto* brandRow = new QHBoxLayout();
  brandRow->setContentsMargins(4, 0, 0, 8);
  brandRow->setSpacing(10);
  auto* brandIcon = new QLabel();
  brandIcon->setFixedSize(28, 28);
  brandIcon->setPixmap(appIcon.pixmap(28, 28));
  auto* brandTitle = new QLabel("LiveSub");
  brandTitle->setObjectName("brandTitle");
  auto* collapseButton = new QToolButton();
  collapseButton->setObjectName("collapseButton");
  collapseButton->setIcon(MakeLineIcon("collapse", QColor("#1c2128")));
  collapseButton->setIconSize(QSize(18, 18));
  collapseButton->setToolTip("折叠菜单栏  Ctrl+B");
  brandRow->addWidget(brandIcon, 0, Qt::AlignVCenter);
  brandRow->addWidget(brandTitle, 1, Qt::AlignVCenter);
  brandRow->addWidget(collapseButton, 0, Qt::AlignVCenter);
  sidebarLayout->addLayout(brandRow);

  auto* navGroup = new QButtonGroup(&window);
  navGroup->setExclusive(true);
  std::vector<QPushButton*> navButtons(7, nullptr);
  std::vector<QLabel*> groupLabels;
  std::vector<QString> navLabels = {
      "首页", "语言和引擎", "云端模型服务", "本地大模型", "试译一句", "设置", "帮助"};
  std::vector<QString> navKinds = {
      "home", "language", "cloud", "local", "translate", "settings", "help"};
  std::vector<QString> pageTitles = navLabels;
  std::vector<bool> navIndented = {true, true, true, true, true, false, false};

  auto addGroup = [&](const QString& text) {
    auto* label = new QLabel(text);
    label->setObjectName("groupLabel");
    sidebarLayout->addWidget(label);
    groupLabels.push_back(label);
  };
  auto addNav = [&](int pageIndex) {
    auto* button = new QPushButton(navLabels[pageIndex]);
    button->setObjectName("navItem");
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setIcon(MakeLineIcon(navKinds[pageIndex], QColor("#1c2128")));
    button->setIconSize(QSize(18, 18));
    button->setProperty("indent", navIndented[pageIndex] ? "true" : "false");
    button->setToolTip(navLabels[pageIndex]);
    navGroup->addButton(button, pageIndex);
    sidebarLayout->addWidget(button);
    navButtons[pageIndex] = button;
    return button;
  };

  addGroup("开始");
  addNav(PAGE_HOME);
  addNav(PAGE_TRANSLATE);
  addGroup("翻译");
  addNav(PAGE_ENGINE);
  addGroup("模型");
  addNav(PAGE_CLOUD);
  addNav(PAGE_LOCAL);
  sidebarLayout->addStretch();
  auto* divider = new QFrame();
  divider->setObjectName("divider");
  divider->setFrameShape(QFrame::HLine);
  sidebarLayout->addWidget(divider);
  addNav(PAGE_SETTINGS);
  addNav(PAGE_HELP);
  navButtons[PAGE_HOME]->setChecked(true);

  auto* content = new QWidget();
  auto* contentLayout = new QVBoxLayout(content);
  contentLayout->setContentsMargins(0, 0, 0, 0);
  contentLayout->setSpacing(0);

  auto* topBar = new QWidget();
  topBar->setObjectName("topBar");
  auto* topBarLayout = new QHBoxLayout(topBar);
  topBarLayout->setContentsMargins(32, 20, 32, 8);
  topBarLayout->setSpacing(12);
  auto* expandButton = new QToolButton();
  expandButton->setObjectName("iconButton");
  expandButton->setIcon(MakeLineIcon("expand", QColor("#1c2128")));
  expandButton->setIconSize(QSize(18, 18));
  expandButton->setToolTip("展开菜单栏  Ctrl+B");
  expandButton->setVisible(false);
  auto* pageTitle = new QLabel("首页");
  pageTitle->setObjectName("pageTitle");
  auto* statusPill = new QLabel("运行中  ·  端口 " + QString::number(server_.Port()));
  statusPill->setObjectName("statusPill");
  topBarLayout->addWidget(expandButton, 0, Qt::AlignVCenter);
  topBarLayout->addWidget(pageTitle, 1, Qt::AlignVCenter);
  topBarLayout->addWidget(statusPill, 0, Qt::AlignVCenter);
  contentLayout->addWidget(topBar);

  auto* pages = new QStackedWidget();
  auto* pageHost = new QWidget();
  auto* pageHostLayout = new QVBoxLayout(pageHost);
  pageHostLayout->setContentsMargins(32, 8, 32, 28);
  pageHostLayout->addWidget(pages);
  contentLayout->addWidget(pageHost, 1);

  auto makeCombo = [](const QStringList& labels) {
    auto* combo = new QComboBox();
    combo->addItems(labels);
    combo->setFixedWidth(180);
    return combo;
  };

  auto* home = MakePage();
  auto* homeLayout = qobject_cast<QVBoxLayout*>(home->layout());
  auto* homeHint = new QLabel("本机服务已经启动。浏览器加载插件后，把端口和令牌填进插件。");
  homeHint->setObjectName("hint");
  homeHint->setWordWrap(true);
  homeLayout->addWidget(homeHint);
  homeLayout->addWidget(MakeCard("服务状态", "当前窗口打开时，本机服务会一起运行。", new QLabel("运行中  ·  端口 " + QString::number(server_.Port()))));
  auto* copyButton = new QPushButton("复制令牌");
  homeLayout->addWidget(MakeCard("本机令牌", "令牌只保存在这台电脑。<br>" + U8(JoinPath(GetAppDataDir(), "token.txt")), copyButton));
  auto* openButton = new QPushButton("打开目录");
  openButton->setObjectName("secondary");
  homeLayout->addWidget(MakeCard("插件目录", U8(U8s(ExtensionDir())), openButton));
  homeLayout->addStretch();
  pages->addWidget(MakeScroll(home));

  auto* enginePage = MakePage();
  auto* engineLayout = qobject_cast<QVBoxLayout*>(enginePage->layout());
  auto* engineHint = new QLabel("改完后会立即保存。选择 DeepSeek 时，翻译会走 DeepSeek。");
  engineHint->setObjectName("hint");
  engineLayout->addWidget(engineHint);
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
  pages->addWidget(MakeScroll(enginePage));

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

  HttpClient httpClient;
  ProviderHub providers(keys_, httpClient, settings_);

  auto* cloudPage = MakePage();
  auto* cloudLayout = qobject_cast<QVBoxLayout*>(cloudPage->layout());
  auto* cloudHint = new QLabel("云端模型服务把服务商说明和 API 密钥放在一起。密钥只保存在这台电脑，不会发给网页。");
  cloudHint->setObjectName("hint");
  cloudHint->setWordWrap(true);
  cloudLayout->addWidget(cloudHint);

  auto* signupCard = new QFrame();
  signupCard->setObjectName("card");
  auto* signupLayout = new QVBoxLayout(signupCard);
  signupLayout->setContentsMargins(18, 16, 18, 16);
  signupLayout->setSpacing(10);
  auto* signupTitle = new QLabel("申请 API 密钥");
  signupTitle->setObjectName("cardTitle");
  auto* signupHint = new QLabel("还没有账号时，先到对应服务商注册并创建密钥，再回到这里填写。");
  signupHint->setObjectName("cardHint");
  signupHint->setWordWrap(true);
  signupLayout->addWidget(signupTitle);
  signupLayout->addWidget(signupHint);
  auto* signupRow = new QHBoxLayout();
  signupRow->setSpacing(8);

  struct CloudRow {
    std::string id;
    QLabel* status = nullptr;
    QLineEdit* edit = nullptr;
    QWidget* drawer = nullptr;
  };
  std::vector<CloudRow> cloudRows;
  auto refreshCloudStatus = [&]() {
    for (auto& row : cloudRows) {
      bool saved = keys_.HasKey(row.id);
      row.status->setText(KeyStatusText(saved));
      row.status->setObjectName(saved ? "keySaved" : "keyMissing");
      row.status->style()->unpolish(row.status);
      row.status->style()->polish(row.status);
    }
  };

  for (const auto& item : providers.ListProviders()) {
    if (item.id == "local" || item.id == "demo") {
      continue;
    }
    CloudRow row;
    row.id = item.id;
    auto* card = new QFrame();
    card->setObjectName("card");
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 16);
    cardLayout->setSpacing(10);

    auto* header = new QHBoxLayout();
    header->setSpacing(12);
    header->addWidget(MakeProviderIcon(U8(item.id), 36), 0, Qt::AlignVCenter);
    auto* text = new QVBoxLayout();
    text->setSpacing(4);
    auto* titleLabel = new QLabel(U8(item.displayName));
    titleLabel->setObjectName("cardTitle");
    auto* hintLabel = new QLabel(U8(item.notes) + "  ·  费用 " + U8(item.costLevel));
    hintLabel->setObjectName("cardHint");
    hintLabel->setWordWrap(true);
    text->addWidget(titleLabel);
    text->addWidget(hintLabel);
    row.status = new QLabel(KeyStatusText(keys_.HasKey(item.id)));
    row.status->setObjectName(keys_.HasKey(item.id) ? "keySaved" : "keyMissing");
    auto* signupButton = new QPushButton("申请密钥");
    signupButton->setObjectName("secondary");
    auto* toggle = new QPushButton("密钥");
    toggle->setObjectName("secondary");
    header->addLayout(text, 1);
    header->addWidget(row.status, 0, Qt::AlignVCenter);
    header->addWidget(signupButton, 0, Qt::AlignVCenter);
    header->addWidget(toggle, 0, Qt::AlignVCenter);
    cardLayout->addLayout(header);

    row.drawer = new QWidget();
    auto* drawerLayout = new QVBoxLayout(row.drawer);
    drawerLayout->setContentsMargins(0, 4, 0, 0);
    drawerLayout->setSpacing(8);
    auto* drawerHint = new QLabel("填写后只保存在本机。留空并保存会清除已有密钥。");
    drawerHint->setObjectName("cardHint");
    row.edit = new QLineEdit();
    row.edit->setEchoMode(QLineEdit::Password);
    row.edit->setPlaceholderText("输入 " + U8(item.displayName) + " 密钥");
    auto* actionRow = new QHBoxLayout();
    auto* saveKey = new QPushButton("保存");
    auto* clearKey = new QPushButton("清除");
    clearKey->setObjectName("secondary");
    auto* drawerSignup = new QPushButton("去申请密钥");
    drawerSignup->setObjectName("secondary");
    actionRow->addWidget(saveKey, 0, Qt::AlignLeft);
    actionRow->addWidget(clearKey, 0, Qt::AlignLeft);
    actionRow->addWidget(drawerSignup, 0, Qt::AlignLeft);
    actionRow->addStretch();
    drawerLayout->addWidget(drawerHint);
    drawerLayout->addWidget(row.edit);
    drawerLayout->addLayout(actionRow);
    row.drawer->setVisible(false);
    cardLayout->addWidget(row.drawer);
    cloudLayout->addWidget(card);

    QWidget* drawer = row.drawer;
    QLineEdit* edit = row.edit;
    std::string providerId = item.id;
    QString signupUrl = ProviderSignupUrl(item.id);
    auto openSignup = [signupUrl]() {
      if (!signupUrl.isEmpty()) {
        QDesktopServices::openUrl(QUrl(signupUrl));
      }
    };
    QObject::connect(signupButton, &QPushButton::clicked, &window, openSignup);
    QObject::connect(drawerSignup, &QPushButton::clicked, &window, openSignup);
    QObject::connect(toggle, &QPushButton::clicked, &window, [drawer]() {
      drawer->setVisible(!drawer->isVisible());
    });

    auto* signupChip = new QPushButton(U8(item.displayName));
    signupChip->setObjectName("secondary");
    signupChip->setIcon(QIcon(LoadProviderPixmap(U8(item.id), 18)));
    signupChip->setIconSize(QSize(18, 18));
    signupChip->setCursor(Qt::PointingHandCursor);
    QObject::connect(signupChip, &QPushButton::clicked, &window, openSignup);
    signupRow->addWidget(signupChip);
    QObject::connect(saveKey, &QPushButton::clicked, &window, [&, providerId, edit]() {
      keys_.SetKey(providerId, U8s(edit->text()));
      keys_.Save();
      edit->clear();
      refreshCloudStatus();
      QMessageBox::information(&window, "LiveSub", "密钥已保存到本机。");
    });
    QObject::connect(clearKey, &QPushButton::clicked, &window, [&, providerId, edit]() {
      keys_.SetKey(providerId, "");
      keys_.Save();
      edit->clear();
      refreshCloudStatus();
    });
    cloudRows.push_back(row);
  }
  signupRow->addStretch();
  signupLayout->addLayout(signupRow);
  cloudLayout->insertWidget(1, signupCard);
  cloudLayout->addWidget(MakeCard("演示模式", "没有填写密钥时，可以用演示模式先跑通流程，不调用外网。", new QLabel("免费")));
  cloudLayout->addStretch();
  pages->addWidget(MakeScroll(cloudPage));

  auto* localPage = MakePage();
  auto* localLayout = qobject_cast<QVBoxLayout*>(localPage->layout());
  auto* localHint = new QLabel("本地大模型是可选项，默认不安装。");
  localHint->setObjectName("hint");
  localLayout->addWidget(localHint);
  bool localAvailable = providers.LocalLlmAvailable();
  QString localText = localAvailable ? "已检测到本机模型服务" : "未检测到本机模型服务";
  if (localAvailable) {
    localText += "\n" + U8(providers.LocalLlmModel());
  }
  auto* useDeepSeek = new QPushButton("改用 DeepSeek");
  auto* useLocal = new QPushButton("改用本地大模型");
  useLocal->setObjectName("secondary");
  localLayout->addWidget(MakeCard("本机模型", "电脑带得动时再安装。<br>" + U8(settings_.Get().localLlmUrl), new QLabel(localText)));
  localLayout->addWidget(useDeepSeek, 0, Qt::AlignLeft);
  localLayout->addWidget(useLocal, 0, Qt::AlignLeft);
  localLayout->addStretch();
  pages->addWidget(MakeScroll(localPage));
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
    translateCombo->setCurrentIndex(1);
    mangaCombo->setCurrentIndex(1);
  });

  auto* translatePage = MakePage();
  auto* translateLayout = qobject_cast<QVBoxLayout*>(translatePage->layout());
  auto* translateHint = new QLabel("输入一句原文，确认当前引擎能否返回译文。");
  translateHint->setObjectName("hint");
  translateLayout->addWidget(translateHint);
  auto* input = new QPlainTextEdit();
  input->setPlaceholderText("输入要翻译的句子");
  input->setMinimumHeight(140);
  auto* result = new QPlainTextEdit();
  result->setReadOnly(true);
  result->setPlaceholderText("译文会显示在这里");
  result->setMinimumHeight(140);
  auto* translateButton = new QPushButton("翻译");
  translateLayout->addWidget(input);
  translateLayout->addWidget(translateButton, 0, Qt::AlignLeft);
  translateLayout->addWidget(result);
  translateLayout->addStretch();
  pages->addWidget(MakeScroll(translatePage));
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

  auto* settingsPage = MakePage();
  auto* settingsLayout = qobject_cast<QVBoxLayout*>(settingsPage->layout());
  auto* settingsHint = new QLabel("缓存和字幕样式集中放在这里。改完后会立即保存。");
  settingsHint->setObjectName("hint");
  settingsLayout->addWidget(settingsHint);
  auto* cacheCount = new QLabel();
  auto refreshCache = [&]() {
    cacheCount->setText("已保存 " + QString::number(cache_.CountCues()) + " 条字幕");
  };
  refreshCache();
  auto* cacheToggle = new QCheckBox("开启");
  cacheToggle->setChecked(settings_.Get().cacheEnabled == 1);
  auto* cacheClear = new QPushButton("清空");
  cacheClear->setObjectName("secondary");
  auto* fontSize = new QLineEdit(QString::number(settings_.Get().overlay.fontSize));
  auto* bottomOffset = new QLineEdit(QString::number(settings_.Get().overlay.bottomOffset));
  fontSize->setFixedWidth(120);
  bottomOffset->setFixedWidth(120);
  settingsLayout->addWidget(MakeCard("本地缓存", "重看同一段内容时可以复用上次结果。", cacheToggle));
  settingsLayout->addWidget(MakeCard("缓存数量", "只统计本机保存的字幕。", cacheCount));
  settingsLayout->addWidget(cacheClear, 0, Qt::AlignLeft);
  settingsLayout->addWidget(MakeCard("字号", "叠加字幕的文字大小。", fontSize));
  settingsLayout->addWidget(MakeCard("底部偏移", "字幕距离画面底部的距离。", bottomOffset));
  settingsLayout->addStretch();
  pages->addWidget(MakeScroll(settingsPage));
  QObject::connect(cacheToggle, &QCheckBox::toggled, &window, [&](bool on) {
    settings_.Get().cacheEnabled = on ? 1 : 0;
    settings_.Save();
  });
  QObject::connect(cacheClear, &QPushButton::clicked, &window, [&]() {
    cache_.ClearAll();
    refreshCache();
  });
  auto saveStyle = [&]() {
    settings_.Get().overlay.fontSize = fontSize->text().toInt();
    settings_.Get().overlay.bottomOffset = bottomOffset->text().toInt();
    settings_.Save();
  };
  QObject::connect(fontSize, &QLineEdit::editingFinished, &window, saveStyle);
  QObject::connect(bottomOffset, &QLineEdit::editingFinished, &window, saveStyle);

  auto* helpPage = MakePage();
  auto* helpLayout = qobject_cast<QVBoxLayout*>(helpPage->layout());
  auto* helpHint = new QLabel("使用说明和运行复查集中放在这里。");
  helpHint->setObjectName("hint");
  helpLayout->addWidget(helpHint);
  helpLayout->addWidget(MakeCard("启动本机服务", "打开 LiveSub 窗口后，本机服务会一起运行。", nullptr));
  helpLayout->addWidget(MakeCard("加载插件", "在 Chrome 或 Edge 里加载插件目录，再把端口和令牌填进插件。", nullptr));
  helpLayout->addWidget(MakeCard("开始翻译", "打开视频或漫画页后，按 Alt+S 或点击页面按钮。", nullptr));
  helpLayout->addWidget(MakeCard("折叠菜单栏", "按 Ctrl+B，或点击左上角按钮，可以收起或展开侧栏。", nullptr));
  auto* reviewList = new QListWidget();
  reviewList->setMinimumHeight(120);
  auto* reviewDetail = new QPlainTextEdit();
  reviewDetail->setReadOnly(true);
  reviewDetail->setMinimumHeight(140);
  auto recent = traceLog_.RecentTraceIds(20);
  for (const auto& id : recent) {
    reviewList->addItem(U8(id));
  }
  if (recent.empty()) {
    reviewDetail->setPlainText("还没有可复查的运行记录。");
  }
  helpLayout->addWidget(MakeCard("运行复查", "选择一条最近记录，查看这次运行的步骤。", nullptr));
  helpLayout->addWidget(reviewList);
  helpLayout->addWidget(reviewDetail);
  helpLayout->addStretch();
  pages->addWidget(MakeScroll(helpPage));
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

  bool sidebarCollapsed = false;
  auto applySidebar = [&]() {
    sidebar->setFixedWidth(sidebarCollapsed ? SIDEBAR_COLLAPSED : SIDEBAR_EXPANDED);
    brandTitle->setVisible(!sidebarCollapsed);
    collapseButton->setVisible(!sidebarCollapsed);
    expandButton->setVisible(sidebarCollapsed);
    for (auto* label : groupLabels) {
      label->setVisible(!sidebarCollapsed);
    }
    for (size_t index = 0; index < navButtons.size(); ++index) {
      auto* button = navButtons[index];
      button->setText(sidebarCollapsed ? QString() : navLabels[index]);
      button->setProperty("indent", sidebarCollapsed ? "false" : (navIndented[index] ? "true" : "false"));
      button->style()->unpolish(button);
      button->style()->polish(button);
      QColor iconColor = button->isChecked() ? QColor(Qt::white) : QColor("#1c2128");
      button->setIcon(MakeLineIcon(navKinds[index], iconColor));
    }
    sidebarLayout->setContentsMargins(sidebarCollapsed ? 10 : 12, 14, sidebarCollapsed ? 10 : 12, 14);
  };
  auto toggleSidebar = [&]() {
    sidebarCollapsed = !sidebarCollapsed;
    applySidebar();
  };
  QObject::connect(collapseButton, &QToolButton::clicked, &window, toggleSidebar);
  QObject::connect(expandButton, &QToolButton::clicked, &window, toggleSidebar);
  auto* collapseShortcut = new QShortcut(QKeySequence("Ctrl+B"), &window);
  QObject::connect(collapseShortcut, &QShortcut::activated, &window, toggleSidebar);

  auto showPage = [&](int pageIndex) {
    if (pageIndex < 0 || pageIndex >= pages->count()) {
      return;
    }
    pages->setCurrentIndex(pageIndex);
    pageTitle->setText(pageTitles[pageIndex]);
    for (size_t index = 0; index < navButtons.size(); ++index) {
      QColor iconColor = static_cast<int>(index) == pageIndex ? QColor(Qt::white) : QColor("#1c2128");
      navButtons[index]->setIcon(MakeLineIcon(navKinds[index], iconColor));
    }
  };
  QObject::connect(navGroup, &QButtonGroup::idClicked, &window, showPage);
  QObject::connect(copyButton, &QPushButton::clicked, &window, [&]() {
    QApplication::clipboard()->setText(U8(ReadTextFile(JoinPath(GetAppDataDir(), "token.txt"))));
    QMessageBox::information(&window, "LiveSub", "令牌已复制。");
  });
  QObject::connect(openButton, &QPushButton::clicked, &window, [&]() {
    QDesktopServices::openUrl(QUrl::fromLocalFile(ExtensionDir()));
  });

  rootLayout->addWidget(sidebar);
  rootLayout->addWidget(content, 1);
  window.setCentralWidget(root);
  applySidebar();
  showPage(PAGE_HOME);
  window.show();
  return app.exec();
}
