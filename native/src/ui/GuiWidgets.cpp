#include "GuiWidgets.h"

#include "AppPaths.h"

#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <algorithm>

static QString U8(const std::string& text) {
  return QString::fromUtf8(text.c_str());
}

QString GuiStyleSheet() {
  return QStringLiteral(
      "QMainWindow, QWidget#root { background: #f4f6f8; color: #1c2128; font-family: 'Microsoft YaHei UI', 'Malgun Gothic', 'Yu Gothic UI', 'Segoe UI', sans-serif; font-size: 14px; }"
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
      "QLabel#modelLine { color: #344054; font-size: 12px; }"
      "QLineEdit, QPlainTextEdit { background: white; border: 1px solid #d0d7de; border-radius: 8px; padding: 6px 8px; min-height: 28px; }"
      "QPushButton { background: #2563eb; color: white; border: none; border-radius: 8px; padding: 8px 14px; }"
      "QPushButton:hover { background: #1d4ed8; }"
      "QPushButton#secondary { background: #eef2f6; color: #1c2128; }"
      "QPushButton#secondary:hover { background: #e5edf7; }"
      "QCheckBox { spacing: 8px; }"
      "QScrollArea { border: none; background: transparent; }"
      "QScrollArea > QWidget > QWidget { background: transparent; }"
      "QScrollBar:vertical { width: 28px; background: transparent; margin: 0; }"
      "QScrollBar:horizontal { height: 28px; background: transparent; margin: 0; }"
      "QScrollBar::handle:vertical, QScrollBar::handle:horizontal { background: transparent; border: none; }"
      "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; background: transparent; }"
      "QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }"
      "QFrame#divider { background: #e5e7eb; max-height: 1px; }");
}

QFrame* MakeCard(const QString& title, const QString& hint, QWidget* control) {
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

QWidget* MakePage() {
  auto* page = new QWidget();
  auto* layout = new QVBoxLayout(page);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(12);
  return page;
}

void ApplyRulerScrollBars(QAbstractScrollArea* area) {
  if (!area) {
    return;
  }
  area->setVerticalScrollBar(new RulerScrollBar(Qt::Vertical, area));
  area->setHorizontalScrollBar(new RulerScrollBar(Qt::Horizontal, area));
}

QScrollArea* MakeScroll(QWidget* page) {
  auto* scroll = new QScrollArea();
  scroll->setWidgetResizable(true);
  scroll->setFrameShape(QFrame::NoFrame);
  ApplyRulerScrollBars(scroll);
  scroll->setWidget(page);
  return scroll;
}

QString FindProviderIconPath(const QString& providerId) {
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

QPixmap LoadProviderPixmap(const QString& providerId, int size) {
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

QLabel* MakeProviderIcon(const QString& providerId, int size) {
  auto* icon = new QLabel();
  icon->setFixedSize(size, size);
  icon->setPixmap(LoadProviderPixmap(providerId, size));
  icon->setScaledContents(true);
  return icon;
}

QString ProviderSignupUrl(const std::string& providerId) {
  if (providerId == "deepseek") return "https://platform.deepseek.com/api_keys";
  if (providerId == "kimi") return "https://platform.kimi.com/console/api-keys";
  if (providerId == "gemini" || providerId == "google") return "https://aistudio.google.com/apikey";
  if (providerId == "openai") return "https://platform.openai.com/api-keys";
  if (providerId == "claude") return "https://platform.claude.com/settings/keys";
  if (providerId == "aliyun") return "https://bailian.console.aliyun.com/?tab=model#/api-key";
  if (providerId == "aws") return "https://console.aws.amazon.com/bedrock/";
  if (providerId == "groq") return "https://console.groq.com/keys";
  if (providerId == "mistral") return "https://console.mistral.ai/api-keys";
  if (providerId == "openrouter") return "https://openrouter.ai/keys";
  if (providerId == "xai") return "https://console.x.ai/";
  return QString();
}

RulerPicker::RulerPicker(QWidget* parent) : QWidget(parent) {
  setMinimumSize(280, 68);
  setCursor(Qt::PointingHandCursor);
  setFocusPolicy(Qt::StrongFocus);
}

void RulerPicker::SetItems(const QStringList& labels, const QStringList& values) {
  labels_ = labels;
  values_ = values;
  if (index_ >= values_.size()) {
    index_ = 0;
  }
  update();
}

void RulerPicker::SetCurrentValue(const QString& value) {
  for (int index = 0; index < values_.size(); ++index) {
    if (values_[index] == value) {
      SetIndex(index, false);
      return;
    }
  }
}

QString RulerPicker::CurrentValue() const {
  if (index_ < 0 || index_ >= values_.size()) {
    return QString();
  }
  return values_[index_];
}

int RulerPicker::CurrentIndex() const {
  return index_;
}

void RulerPicker::SetChangeHandler(std::function<void(int)> handler) {
  handler_ = std::move(handler);
}

QSize RulerPicker::sizeHint() const {
  return QSize(300, 68);
}

int RulerPicker::IndexAt(int x) const {
  if (values_.isEmpty()) {
    return 0;
  }
  int left = 16;
  int right = width() - 16;
  int span = std::max(1, right - left);
  int clamped = std::min(std::max(x, left), right);
  int index = static_cast<int>((clamped - left) * values_.size() / (span + 1));
  return std::min(index, static_cast<int>(values_.size()) - 1);
}

void RulerPicker::SetIndex(int index, bool notify) {
  if (values_.isEmpty()) {
    return;
  }
  int next = std::min(std::max(index, 0), static_cast<int>(values_.size()) - 1);
  if (next == index_) {
    update();
    return;
  }
  index_ = next;
  update();
  if (notify && handler_) {
    handler_(index_);
  }
}

void RulerPicker::paintEvent(QPaintEvent*) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(QPen(QColor("#d0d7de")));
  painter.setBrush(QColor("#ffffff"));
  painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 10, 10);

  QString current = labels_.isEmpty() ? QString() : labels_[index_];
  painter.setPen(QColor("#1c2128"));
  painter.drawText(QRect(12, 6, width() - 24, 20), Qt::AlignCenter, current);

  int left = 16;
  int right = width() - 16;
  int baseY = 46;
  painter.setPen(QPen(QColor("#98a2b3"), 1.4));
  painter.drawLine(left, baseY, right, baseY);

  int count = std::max(1, static_cast<int>(values_.size()));
  for (int index = 0; index < count; ++index) {
    int x = left + (count == 1 ? (right - left) / 2 : index * (right - left) / (count - 1));
    bool selected = index == index_;
    int tick = selected ? 16 : (index % 2 == 0 ? 10 : 6);
    painter.setPen(QPen(selected ? QColor("#2563eb") : QColor("#98a2b3"), selected ? 2.2 : 1.2));
    painter.drawLine(x, baseY - tick, x, baseY + 4);
  }
}

void RulerPicker::mousePressEvent(QMouseEvent* event) {
  SetIndex(IndexAt(event->pos().x()), true);
}

void RulerPicker::wheelEvent(QWheelEvent* event) {
  int delta = event->angleDelta().y() > 0 ? -1 : 1;
  SetIndex(index_ + delta, true);
}

RulerScrollBar::RulerScrollBar(Qt::Orientation orientation, QWidget* parent)
    : QScrollBar(orientation, parent) {
  setCursor(Qt::PointingHandCursor);
  setFocusPolicy(Qt::StrongFocus);
  if (orientation == Qt::Vertical) {
    setFixedWidth(28);
  } else {
    setFixedHeight(28);
  }
}

QSize RulerScrollBar::sizeHint() const {
  if (orientation() == Qt::Vertical) {
    return QSize(28, 120);
  }
  return QSize(120, 28);
}

int RulerScrollBar::TrackStart() const {
  return 10;
}

int RulerScrollBar::TrackEnd() const {
  int length = orientation() == Qt::Vertical ? height() : width();
  return std::max(TrackStart() + 1, length - 10);
}

void RulerScrollBar::SetValueFromPos(int pos) {
  int start = TrackStart();
  int end = TrackEnd();
  int span = std::max(1, end - start);
  int clamped = std::min(std::max(pos, start), end);
  int range = maximum() - minimum();
  int next = minimum();
  if (range > 0) {
    next = minimum() + (clamped - start) * range / span;
  }
  setValue(next);
}

void RulerScrollBar::paintEvent(QPaintEvent*) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.fillRect(rect(), QColor("#f4f6f8"));

  bool vertical = orientation() == Qt::Vertical;
  int start = TrackStart();
  int end = TrackEnd();
  int span = std::max(1, end - start);
  int range = std::max(0, maximum() - minimum());
  double ratio = range == 0 ? 0.0 : double(value() - minimum()) / double(range);
  int marker = start + static_cast<int>(ratio * span);

  int tickCount = std::max(8, span / 12);
  for (int index = 0; index <= tickCount; ++index) {
    int pos = start + index * span / tickCount;
    bool major = index % 4 == 0;
    int tick = major ? 12 : 7;
    painter.setPen(QPen(QColor("#98a2b3"), major ? 1.6 : 1.1));
    if (vertical) {
      painter.drawLine(width() - 8 - tick, pos, width() - 8, pos);
    } else {
      painter.drawLine(pos, height() - 8 - tick, pos, height() - 8);
    }
  }

  if (vertical) {
    painter.setPen(QPen(QColor("#d0d7de"), 1.4));
    painter.drawLine(width() - 8, start, width() - 8, end);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#dbeafe"));
    painter.drawRoundedRect(QRectF(3, marker - 11, width() - 6, 22), 8, 8);
    painter.setPen(QPen(QColor("#2563eb"), 2.2));
    painter.drawLine(4, marker, width() - 6, marker);
  } else {
    painter.setPen(QPen(QColor("#d0d7de"), 1.4));
    painter.drawLine(start, height() - 8, end, height() - 8);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#dbeafe"));
    painter.drawRoundedRect(QRectF(marker - 11, 3, 22, height() - 6), 8, 8);
    painter.setPen(QPen(QColor("#2563eb"), 2.2));
    painter.drawLine(marker, 4, marker, height() - 6);
  }
}

void RulerScrollBar::mousePressEvent(QMouseEvent* event) {
  dragging_ = true;
  SetValueFromPos(orientation() == Qt::Vertical ? event->pos().y() : event->pos().x());
}

void RulerScrollBar::mouseMoveEvent(QMouseEvent* event) {
  if (!dragging_) {
    return;
  }
  SetValueFromPos(orientation() == Qt::Vertical ? event->pos().y() : event->pos().x());
}

void RulerScrollBar::mouseReleaseEvent(QMouseEvent* event) {
  dragging_ = false;
  SetValueFromPos(orientation() == Qt::Vertical ? event->pos().y() : event->pos().x());
}

void RulerScrollBar::wheelEvent(QWheelEvent* event) {
  int steps = event->angleDelta().y() / 120;
  if (steps == 0) {
    steps = event->angleDelta().y() > 0 ? 1 : -1;
  }
  int tick = std::max(1, singleStep());
  setValue(value() - steps * tick * 3);
  event->accept();
}
