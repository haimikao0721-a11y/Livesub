#include "GuiApp.h"

#include "AppPaths.h"
#include "GuiWidgets.h"
#include "HttpClient.h"
#include "LanguageStore.h"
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
#include <QRect>
#include <QScrollArea>
#include <QShortcut>
#include <QStackedWidget>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include <functional>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

static const int SIDEBAR_EXPANDED = 268;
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

static QString Tr(const char* key) {
  return U8(SharedLanguages().Text(key));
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

static QString LocaleInsertDir() {
  std::string dir = JoinPath(GetAppDataDir(), "locales");
  EnsureDirectory(dir);
  return U8(dir);
}

static QString KeyStatusText(bool saved) {
  return saved ? Tr("keySaved") : Tr("keyMissing");
}

static QString ProviderTitle(const std::string& id, const std::string& fallback) {
  if (id == "aliyun") return Tr("nameAliyun");
  if (id == "custom") return Tr("nameCustom");
  if (id == "local") return Tr("nameLocal");
  if (id == "demo") return Tr("nameDemo");
  return U8(fallback);
}

static QString ProviderNote(const std::string& id, const std::string& fallback) {
  if (id == "xai") return Tr("noteXai");
  if (id == "deepseek") return Tr("noteDeepseek");
  if (id == "kimi") return Tr("noteKimi");
  if (id == "gemini") return Tr("noteGemini");
  if (id == "openai") return Tr("noteOpenai");
  if (id == "claude") return Tr("noteClaude");
  if (id == "aliyun") return Tr("noteAliyun");
  if (id == "aws") return Tr("noteAws");
  if (id == "groq") return Tr("noteGroq");
  if (id == "mistral") return Tr("noteMistral");
  if (id == "openrouter") return Tr("noteOpenrouter");
  if (id == "custom") return Tr("noteCustom");
  if (id == "local") return Tr("noteLocal");
  if (id == "demo") return Tr("noteDemo");
  return U8(fallback);
}

static void FillLangRuler(RulerPicker* ruler, bool allowAuto) {
  QStringList labels;
  QStringList values;
  const auto codes = allowAuto ? SharedLanguages().SourceCodes() : SharedLanguages().TargetCodes();
  for (const auto& code : codes) {
    values << U8(code);
    labels << U8(SharedLanguages().LangName(code));
  }
  ruler->SetItems(labels, values);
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
  app.setStyleSheet(GuiStyleSheet());

  QString iconPath = FindIconPath();
  QIcon appIcon(iconPath);
  app.setWindowIcon(appIcon);
  LoadSharedLanguages(settings_.Get().uiLang);
#ifdef _WIN32
  HWND consoleWindow = GetConsoleWindow();
  if (consoleWindow) {
    ShowWindow(consoleWindow, SW_HIDE);
  }
#endif

  int exitCode = 0;
  int startPage = PAGE_HOME;
  QRect savedGeometry;
  bool savedMaximized = false;
  bool hasSavedGeometry = false;
  while (true) {
    bool reloadUi = false;
    QMainWindow window;
    window.setWindowTitle("LiveSub");
    window.setWindowIcon(appIcon);
    window.resize(1180, 780);
    window.setMinimumSize(980, 640);
    if (hasSavedGeometry) {
      window.setGeometry(savedGeometry);
      if (savedMaximized) {
        window.showMaximized();
      }
    }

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
    auto* collapseButton = new QToolButton();
    collapseButton->setObjectName("collapseButton");
    collapseButton->setIcon(MakeLineIcon("collapse", QColor("#1c2128")));
    collapseButton->setIconSize(QSize(18, 18));
    collapseButton->setToolTip(Tr("collapseMenu"));
    brandRow->addStretch();
    brandRow->addWidget(collapseButton, 0, Qt::AlignVCenter);
    sidebarLayout->addLayout(brandRow);

    auto* navGroup = new QButtonGroup(&window);
    navGroup->setExclusive(true);
    std::vector<QPushButton*> navButtons(7, nullptr);
    std::vector<QLabel*> groupLabels;
    std::vector<QString> navLabels = {
        Tr("navHome"), Tr("navLanguage"), Tr("navCloud"), Tr("navLocal"), Tr("navTranslate"), Tr("navSettings"), Tr("navHelp")};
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

    addGroup(Tr("groupStart"));
    addNav(PAGE_HOME);
    addNav(PAGE_TRANSLATE);
    addGroup(Tr("groupTranslate"));
    addNav(PAGE_ENGINE);
    addGroup(Tr("groupModel"));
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
    expandButton->setToolTip(Tr("expandMenu"));
    expandButton->setVisible(false);
    auto* pageTitle = new QLabel(Tr("navHome"));
    pageTitle->setObjectName("pageTitle");
    auto* statusPill = new QLabel(Tr("running") + "  ·  " + QString::number(server_.Port()));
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

    auto makeRuler = [](const QStringList& labels, const QStringList& values) {
      auto* ruler = new RulerPicker();
      ruler->SetItems(labels, values);
      return ruler;
    };

    auto* home = MakePage();
    auto* homeLayout = qobject_cast<QVBoxLayout*>(home->layout());
    auto* homeHint = new QLabel(Tr("homeHint"));
    homeHint->setObjectName("hint");
    homeHint->setWordWrap(true);
    homeLayout->addWidget(homeHint);
    homeLayout->addWidget(MakeCard(Tr("serviceStatus"), Tr("serviceStatusHint"), new QLabel(Tr("running") + "  ·  " + QString::number(server_.Port()))));
    auto* copyButton = new QPushButton(Tr("copyToken"));
    homeLayout->addWidget(MakeCard(Tr("tokenTitle"), Tr("tokenHint") + "<br>" + U8(JoinPath(GetAppDataDir(), "token.txt")), copyButton));
    auto* openButton = new QPushButton(Tr("openFolder"));
    openButton->setObjectName("secondary");
    homeLayout->addWidget(MakeCard(Tr("extensionTitle"), U8(U8s(ExtensionDir())), openButton));
    homeLayout->addStretch();
    pages->addWidget(MakeScroll(home));

    auto* enginePage = MakePage();
    auto* engineLayout = qobject_cast<QVBoxLayout*>(enginePage->layout());
    auto* engineHint = new QLabel(Tr("engineHint"));
    engineHint->setObjectName("hint");
    engineHint->setWordWrap(true);
    engineLayout->addWidget(engineHint);
    auto* targetRuler = new RulerPicker();
    auto* sourceRuler = new RulerPicker();
    FillLangRuler(targetRuler, false);
    FillLangRuler(sourceRuler, true);
    auto* asrRuler = makeRuler(
        {"DeepSeek", "Google Gemini", "OpenAI", Tr("nameAliyun"), Tr("nameLocal"), Tr("nameDemo")},
        {"deepseek", "gemini", "openai", "aliyun", "local", "demo"});
    QStringList translateLabels = {
        "SpaceXSI", "DeepSeek", "Kimi", "Google Gemini", "OpenAI", "Claude", Tr("nameAliyun"), "AWS", "Groq",
        "Mistral", "OpenRouter", Tr("nameCustom"), Tr("nameLocal"), Tr("nameDemo")};
    QStringList translateValues = {
        "xai", "deepseek", "kimi", "gemini", "openai", "claude", "aliyun", "aws", "groq",
        "mistral", "openrouter", "custom", "local", "demo"};
    auto* translateRuler = makeRuler(translateLabels, translateValues);
    auto* mangaRuler = makeRuler(translateLabels, translateValues);
    auto* openModeBox = new QCheckBox(Tr("enabled"));
    auto* openDictBox = new QCheckBox(Tr("enabled"));
    engineLayout->addWidget(MakeCard(Tr("targetLang"), Tr("targetLangHint"), targetRuler));
    engineLayout->addWidget(MakeCard(Tr("sourceLang"), Tr("sourceLangHint"), sourceRuler));
    engineLayout->addWidget(MakeCard(Tr("asrEngine"), Tr("asrEngineHint"), asrRuler));
    engineLayout->addWidget(MakeCard(Tr("translateEngine"), Tr("translateEngineHint"), translateRuler));
    engineLayout->addWidget(MakeCard(Tr("mangaEngine"), Tr("mangaEngineHint"), mangaRuler));
    engineLayout->addWidget(MakeCard(Tr("openMode"), Tr("openModeHint"), openModeBox));
    engineLayout->addWidget(MakeCard(Tr("openDict"), Tr("openDictHint"), openDictBox));
    engineLayout->addStretch();
    pages->addWidget(MakeScroll(enginePage));

    const auto& current = settings_.Get();
    targetRuler->SetCurrentValue(U8(current.targetLang));
    sourceRuler->SetCurrentValue(U8(current.sourceLang));
    asrRuler->SetCurrentValue(U8(current.asrProvider));
    translateRuler->SetCurrentValue(U8(current.translateProvider));
    mangaRuler->SetCurrentValue(U8(current.mangaProvider));
    openModeBox->setChecked(current.openMode);
    openDictBox->setChecked(current.openDict);

    auto saveEngine = [&]() {
      auto& settings = settings_.Get();
      settings.targetLang = U8s(targetRuler->CurrentValue());
      settings.sourceLang = U8s(sourceRuler->CurrentValue());
      settings.asrProvider = U8s(asrRuler->CurrentValue());
      settings.translateProvider = U8s(translateRuler->CurrentValue());
      settings.mangaProvider = U8s(mangaRuler->CurrentValue());
      settings.openMode = openModeBox->isChecked();
      settings.openDict = openDictBox->isChecked();
      settings_.Save();
    };
    targetRuler->SetChangeHandler([&](int) { saveEngine(); });
    sourceRuler->SetChangeHandler([&](int) { saveEngine(); });
    asrRuler->SetChangeHandler([&](int) { saveEngine(); });
    translateRuler->SetChangeHandler([&](int) {
      if (translateRuler->CurrentValue() == "deepseek") {
        openModeBox->setChecked(false);
      }
      saveEngine();
    });
    mangaRuler->SetChangeHandler([&](int) { saveEngine(); });
    QObject::connect(openModeBox, &QCheckBox::toggled, &window, saveEngine);
    QObject::connect(openDictBox, &QCheckBox::toggled, &window, saveEngine);

    HttpClient httpClient;
    ProviderHub providers(keys_, httpClient, settings_);

    auto* cloudPage = MakePage();
    auto* cloudLayout = qobject_cast<QVBoxLayout*>(cloudPage->layout());
    auto* cloudHint = new QLabel(Tr("cloudHint"));
    cloudHint->setObjectName("hint");
    cloudHint->setWordWrap(true);
    cloudLayout->addWidget(cloudHint);

    auto* signupCard = new QFrame();
    signupCard->setObjectName("card");
    auto* signupLayout = new QVBoxLayout(signupCard);
    signupLayout->setContentsMargins(18, 16, 18, 16);
    signupLayout->setSpacing(10);
    auto* signupTitle = new QLabel(Tr("signupTitle"));
    signupTitle->setObjectName("cardTitle");
    auto* signupHint = new QLabel(Tr("signupHint"));
    signupHint->setObjectName("cardHint");
    signupHint->setWordWrap(true);
    signupLayout->addWidget(signupTitle);
    signupLayout->addWidget(signupHint);
    auto* signupRow = new QHBoxLayout();
    signupRow->setSpacing(8);
    auto* signupRow2 = new QHBoxLayout();
    signupRow2->setSpacing(8);
    int signupCount = 0;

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
      auto* titleLabel = new QLabel(ProviderTitle(item.id, item.displayName));
      titleLabel->setObjectName("cardTitle");
      auto* hintLabel = new QLabel(ProviderNote(item.id, item.notes) + "  ·  " + Tr("costLabel") + " " + U8(item.costLevel));
      hintLabel->setObjectName("cardHint");
      hintLabel->setWordWrap(true);
      text->addWidget(titleLabel);
      text->addWidget(hintLabel);
      row.status = new QLabel(KeyStatusText(keys_.HasKey(item.id)));
      row.status->setObjectName(keys_.HasKey(item.id) ? "keySaved" : "keyMissing");
      auto* signupButton = new QPushButton(Tr("signupKey"));
      signupButton->setObjectName("secondary");
      auto* testButton = new QPushButton(Tr("testLink"));
      testButton->setObjectName("secondary");
      auto* toggle = new QPushButton(Tr("keyDrawer"));
      toggle->setObjectName("secondary");
      header->addLayout(text, 1);
      header->addWidget(row.status, 0, Qt::AlignVCenter);
      cardLayout->addLayout(header);
      auto* actionHeader = new QHBoxLayout();
      actionHeader->setSpacing(8);
      actionHeader->addStretch();
      if (item.id != "custom") {
        actionHeader->addWidget(signupButton);
      }
      actionHeader->addWidget(testButton);
      actionHeader->addWidget(toggle);
      cardLayout->addLayout(actionHeader);

      auto* modelLine = new QLabel(Tr("modelListHint"));
      modelLine->setObjectName("modelLine");
      modelLine->setWordWrap(true);
      cardLayout->addWidget(modelLine);

      QLineEdit* customUrlEdit = nullptr;
      QLineEdit* customModelEdit = nullptr;
      QLineEdit* awsRegionEdit = nullptr;
      if (item.id == "custom") {
        auto* urlHint = new QLabel(Tr("customUrlHint"));
        urlHint->setObjectName("cardHint");
        customUrlEdit = new QLineEdit(U8(settings_.Get().customUrl));
        customUrlEdit->setPlaceholderText("https://example.com/v1/chat/completions");
        auto* modelHint = new QLabel(Tr("customModelHint"));
        modelHint->setObjectName("cardHint");
        customModelEdit = new QLineEdit(U8(settings_.Get().customModel));
        customModelEdit->setPlaceholderText(Tr("customModelPlaceholder"));
        cardLayout->addWidget(urlHint);
        cardLayout->addWidget(customUrlEdit);
        cardLayout->addWidget(modelHint);
        cardLayout->addWidget(customModelEdit);
      }
      if (item.id == "aws") {
        auto* regionHint = new QLabel(Tr("awsRegionHint"));
        regionHint->setObjectName("cardHint");
        awsRegionEdit = new QLineEdit(U8(settings_.Get().awsRegion));
        awsRegionEdit->setPlaceholderText("us-east-1");
        cardLayout->addWidget(regionHint);
        cardLayout->addWidget(awsRegionEdit);
      }

      row.drawer = new QWidget();
      auto* drawerLayout = new QVBoxLayout(row.drawer);
      drawerLayout->setContentsMargins(0, 4, 0, 0);
      drawerLayout->setSpacing(8);
      auto* drawerHint = new QLabel(Tr("drawerHint"));
      drawerHint->setObjectName("cardHint");
      row.edit = new QLineEdit();
      row.edit->setEchoMode(QLineEdit::Password);
      row.edit->setPlaceholderText(Tr("keyPlaceholder"));
      auto* actionRow = new QHBoxLayout();
      auto* saveKey = new QPushButton(Tr("save"));
      auto* clearKey = new QPushButton(Tr("clear"));
      clearKey->setObjectName("secondary");
      auto* drawerSignup = new QPushButton(Tr("goSignup"));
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
      QObject::connect(testButton, &QPushButton::clicked, &window, [&, providerId, modelLine, customUrlEdit, customModelEdit, awsRegionEdit, testButton]() {
        if (customUrlEdit) {
          settings_.Get().customUrl = U8s(customUrlEdit->text().trimmed());
        }
        if (customModelEdit) {
          settings_.Get().customModel = U8s(customModelEdit->text().trimmed());
        }
        if (awsRegionEdit) {
          settings_.Get().awsRegion = U8s(awsRegionEdit->text().trimmed());
        }
        settings_.Save();
        testButton->setEnabled(false);
        testButton->setText(Tr("testing"));
        QApplication::processEvents();
        auto link = providers.TestLink(providerId);
        auto models = providers.ListModels(providerId);
        QString text = link.ok ? U8(link.text) : U8(link.error);
        if (!models.empty()) {
          text += "<br>";
          int shown = 0;
          for (const auto& model : models) {
            if (shown >= 8) {
              text += QString::number(static_cast<int>(models.size()) - shown) + " " + Tr("modelsMore") + "<br>";
              break;
            }
            text += U8(model.displayName) + "  ·  " + (model.multimodal ? Tr("multimodal") : Tr("textOnly"));
            if (!model.modalitySource.empty()) {
              text += "  ·  " + U8(model.modalitySource);
            }
            text += "<br>";
            shown += 1;
          }
        }
        modelLine->setTextFormat(Qt::RichText);
        modelLine->setText(text);
        testButton->setEnabled(true);
        testButton->setText(Tr("testLink"));
      });
      if (customUrlEdit) {
        QObject::connect(customUrlEdit, &QLineEdit::editingFinished, &window, [&, customUrlEdit]() {
          settings_.Get().customUrl = U8s(customUrlEdit->text().trimmed());
          settings_.Save();
        });
      }
      if (customModelEdit) {
        QObject::connect(customModelEdit, &QLineEdit::editingFinished, &window, [&, customModelEdit, providerId]() {
          settings_.Get().customModel = U8s(customModelEdit->text().trimmed());
          settings_.Get().providerModels[providerId] = settings_.Get().customModel;
          settings_.Save();
        });
      }
      if (awsRegionEdit) {
        QObject::connect(awsRegionEdit, &QLineEdit::editingFinished, &window, [&, awsRegionEdit]() {
          settings_.Get().awsRegion = U8s(awsRegionEdit->text().trimmed());
          settings_.Save();
        });
      }

      auto* signupChip = new QPushButton(ProviderTitle(item.id, item.displayName));
      signupChip->setObjectName("secondary");
      signupChip->setIcon(QIcon(LoadProviderPixmap(U8(item.id), 18)));
      signupChip->setIconSize(QSize(18, 18));
      signupChip->setCursor(Qt::PointingHandCursor);
      QObject::connect(signupChip, &QPushButton::clicked, &window, openSignup);
      if (item.id != "custom") {
        if (signupCount < 6) {
          signupRow->addWidget(signupChip);
        } else {
          signupRow2->addWidget(signupChip);
        }
        signupCount += 1;
      } else {
        signupChip->deleteLater();
      }
      QObject::connect(saveKey, &QPushButton::clicked, &window, [&, providerId, edit]() {
        keys_.SetKey(providerId, U8s(edit->text()));
        keys_.Save();
        edit->clear();
        refreshCloudStatus();
        QMessageBox::information(&window, "LiveSub", Tr("keySavedBox"));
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
    signupRow2->addStretch();
    signupLayout->addLayout(signupRow);
    signupLayout->addLayout(signupRow2);
    cloudLayout->insertWidget(1, signupCard);
    cloudLayout->addWidget(MakeCard(Tr("demoMode"), Tr("demoModeHint"), new QLabel(Tr("free"))));
    cloudLayout->addStretch();
    pages->addWidget(MakeScroll(cloudPage));

    auto* localPage = MakePage();
    auto* localLayout = qobject_cast<QVBoxLayout*>(localPage->layout());
    auto* localHint = new QLabel(Tr("localHint"));
    localHint->setObjectName("hint");
    localLayout->addWidget(localHint);
    bool localAvailable = providers.LocalLlmAvailable();
    QString localText = localAvailable ? Tr("localDetected") : Tr("localMissing");
    if (localAvailable) {
      localText += "\n" + U8(providers.LocalLlmModel());
    }
    auto* useDeepSeek = new QPushButton(Tr("useDeepSeek"));
    auto* useLocal = new QPushButton(Tr("useLocal"));
    useLocal->setObjectName("secondary");
    localLayout->addWidget(MakeCard(Tr("localTitle"), Tr("localCardHint") + "<br>" + U8(settings_.Get().localLlmUrl), new QLabel(localText)));
    localLayout->addWidget(useDeepSeek, 0, Qt::AlignLeft);
    localLayout->addWidget(useLocal, 0, Qt::AlignLeft);
    localLayout->addStretch();
    pages->addWidget(MakeScroll(localPage));
    QObject::connect(useDeepSeek, &QPushButton::clicked, &window, [&]() {
      settings_.Get().translateProvider = "deepseek";
      settings_.Get().mangaProvider = "deepseek";
      settings_.Get().openMode = false;
      settings_.Save();
      translateRuler->SetCurrentValue("deepseek");
      mangaRuler->SetCurrentValue("deepseek");
      openModeBox->setChecked(false);
    });
    QObject::connect(useLocal, &QPushButton::clicked, &window, [&]() {
      if (!providers.LocalLlmAvailable()) {
        QMessageBox::information(&window, "LiveSub", Tr("localMissingBox"));
        return;
      }
      settings_.Get().translateProvider = "local";
      settings_.Get().mangaProvider = "local";
      settings_.Save();
      translateRuler->SetCurrentValue("local");
      mangaRuler->SetCurrentValue("local");
    });

    auto* translatePage = MakePage();
    auto* translateLayout = qobject_cast<QVBoxLayout*>(translatePage->layout());
    auto* translateHint = new QLabel(Tr("translatePageHint"));
    translateHint->setObjectName("hint");
    translateLayout->addWidget(translateHint);
    auto* input = new QPlainTextEdit();
    input->setPlaceholderText(Tr("inputPlaceholder"));
    input->setMinimumHeight(140);
    ApplyRulerScrollBars(input);
    auto* result = new QPlainTextEdit();
    result->setReadOnly(true);
    result->setPlaceholderText(Tr("resultPlaceholder"));
    result->setMinimumHeight(140);
    ApplyRulerScrollBars(result);
    auto* translateButton = new QPushButton(Tr("translate"));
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
      translateButton->setText(Tr("translating"));
      QApplication::processEvents();
      auto cue = engine_.TranslateText(U8s(text), settings_.Get().sourceLang);
      result->setPlainText(U8(cue.translatedText));
      translateButton->setEnabled(true);
      translateButton->setText(Tr("translate"));
    });

    auto* settingsPage = MakePage();
    auto* settingsLayout = qobject_cast<QVBoxLayout*>(settingsPage->layout());
    auto* settingsHint = new QLabel(Tr("settingsHint"));
    settingsHint->setObjectName("hint");
    settingsHint->setWordWrap(true);
    settingsLayout->addWidget(settingsHint);
    auto* uiLangRuler = new RulerPicker();
    FillLangRuler(uiLangRuler, false);
    uiLangRuler->SetCurrentValue(U8(settings_.Get().uiLang));
    auto* openLocaleButton = new QPushButton(Tr("openLocaleFolder"));
    openLocaleButton->setObjectName("secondary");
    settingsLayout->addWidget(MakeCard(Tr("uiLang"), Tr("uiLangHint"), uiLangRuler));
    settingsLayout->addWidget(MakeCard(Tr("localeFolder"), Tr("localeFolderHint") + "<br>" + LocaleInsertDir(), openLocaleButton));
    auto* cacheCount = new QLabel();
    auto refreshCache = [&]() {
      cacheCount->setText(Tr("cacheCountValue") + " " + QString::number(cache_.CountCues()) + " " + Tr("cacheCountUnit"));
    };
    refreshCache();
    auto* cacheToggle = new QCheckBox(Tr("enabled"));
    cacheToggle->setChecked(settings_.Get().cacheEnabled == 1);
    auto* cacheClear = new QPushButton(Tr("clearCache"));
    cacheClear->setObjectName("secondary");
    auto* fontSize = new QLineEdit(QString::number(settings_.Get().overlay.fontSize));
    auto* bottomOffset = new QLineEdit(QString::number(settings_.Get().overlay.bottomOffset));
    fontSize->setFixedWidth(120);
    bottomOffset->setFixedWidth(120);
    settingsLayout->addWidget(MakeCard(Tr("cacheTitle"), Tr("cacheHint"), cacheToggle));
    settingsLayout->addWidget(MakeCard(Tr("cacheCountTitle"), Tr("cacheCountHint"), cacheCount));
    settingsLayout->addWidget(cacheClear, 0, Qt::AlignLeft);
    settingsLayout->addWidget(MakeCard(Tr("fontSize"), Tr("fontSizeHint"), fontSize));
    settingsLayout->addWidget(MakeCard(Tr("bottomOffset"), Tr("bottomOffsetHint"), bottomOffset));
    settingsLayout->addStretch();
    pages->addWidget(MakeScroll(settingsPage));
    uiLangRuler->SetChangeHandler([&](int) {
      std::string nextLang = U8s(uiLangRuler->CurrentValue());
      if (nextLang.empty() || nextLang == settings_.Get().uiLang) {
        return;
      }
      settings_.Get().uiLang = nextLang;
      settings_.Save();
      LoadSharedLanguages(nextLang);
      savedGeometry = window.geometry();
      savedMaximized = window.isMaximized();
      hasSavedGeometry = true;
      reloadUi = true;
      window.close();
    });
    QObject::connect(openLocaleButton, &QPushButton::clicked, &window, [&]() {
      QDesktopServices::openUrl(QUrl::fromLocalFile(LocaleInsertDir()));
    });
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
    auto* helpHint = new QLabel(Tr("helpHint"));
    helpHint->setObjectName("hint");
    helpLayout->addWidget(helpHint);
    helpLayout->addWidget(MakeCard(Tr("helpStart"), Tr("helpStartHint"), nullptr));
    helpLayout->addWidget(MakeCard(Tr("helpLoad"), Tr("helpLoadHint"), nullptr));
    helpLayout->addWidget(MakeCard(Tr("helpBegin"), Tr("helpBeginHint"), nullptr));
    helpLayout->addWidget(MakeCard(Tr("helpCollapse"), Tr("helpCollapseHint"), nullptr));
    auto* reviewList = new QListWidget();
    reviewList->setMinimumHeight(120);
    ApplyRulerScrollBars(reviewList);
    auto* reviewDetail = new QPlainTextEdit();
    reviewDetail->setReadOnly(true);
    reviewDetail->setMinimumHeight(140);
    ApplyRulerScrollBars(reviewDetail);
    auto recent = traceLog_.RecentTraceIds(20);
    for (const auto& id : recent) {
      reviewList->addItem(U8(id));
    }
    if (recent.empty()) {
      reviewDetail->setPlainText(Tr("noTrace"));
    }
    helpLayout->addWidget(MakeCard(Tr("reviewTitle"), Tr("reviewHint"), nullptr));
    helpLayout->addWidget(reviewList);
    helpLayout->addWidget(reviewDetail);
    helpLayout->addStretch();
    pages->addWidget(MakeScroll(helpPage));
    auto refreshReview = [&]() {
      QString selected = reviewList->currentItem() ? reviewList->currentItem()->text() : QString();
      reviewList->clear();
      auto ids = traceLog_.RecentTraceIds(20);
      for (const auto& id : ids) {
        reviewList->addItem(U8(id));
      }
      if (ids.empty()) {
        reviewDetail->setPlainText(Tr("noTrace"));
        return;
      }
      int row = reviewList->count() - 1;
      if (!selected.isEmpty()) {
        auto matches = reviewList->findItems(selected, Qt::MatchExactly);
        if (!matches.empty()) {
          row = reviewList->row(matches.front());
        }
      }
      reviewList->setCurrentRow(row);
    };
    QObject::connect(reviewList, &QListWidget::currentRowChanged, &window, [&](int row) {
      if (row < 0 || row >= reviewList->count() || !reviewList->item(row)) {
        return;
      }
      std::string traceId = U8s(reviewList->item(row)->text());
      QString detail;
      for (const auto& event : traceLog_.Load(traceId)) {
        detail += U8(event.level + "  " + event.stage + "  " + event.result + "  " + std::to_string(event.durationMs) + "ms  " + event.message + "\n");
      }
      reviewDetail->setPlainText(detail);
    });

    bool sidebarCollapsed = false;
    auto applySidebar = [&]() {
      sidebar->setFixedWidth(sidebarCollapsed ? SIDEBAR_COLLAPSED : SIDEBAR_EXPANDED);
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
      if (pageIndex == PAGE_HELP) {
        refreshReview();
      }
      for (size_t index = 0; index < navButtons.size(); ++index) {
        QColor iconColor = static_cast<int>(index) == pageIndex ? QColor(Qt::white) : QColor("#1c2128");
        navButtons[index]->setIcon(MakeLineIcon(navKinds[index], iconColor));
      }
    };
    QObject::connect(navGroup, &QButtonGroup::idClicked, &window, showPage);
    QObject::connect(copyButton, &QPushButton::clicked, &window, [&]() {
      QApplication::clipboard()->setText(U8(ReadTextFile(JoinPath(GetAppDataDir(), "token.txt"))));
      QMessageBox::information(&window, "LiveSub", Tr("tokenCopied"));
    });
    QObject::connect(openButton, &QPushButton::clicked, &window, [&]() {
      QDesktopServices::openUrl(QUrl::fromLocalFile(ExtensionDir()));
    });

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(content, 1);
    window.setCentralWidget(root);
    applySidebar();
    showPage(startPage);
    if (startPage >= 0 && startPage < static_cast<int>(navButtons.size()) && navButtons[startPage]) {
      navButtons[startPage]->setChecked(true);
    }
    window.show();
    exitCode = app.exec();
    if (!reloadUi) {
      break;
    }
    startPage = PAGE_SETTINGS;
  }
  return exitCode;
}
