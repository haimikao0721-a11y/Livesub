#pragma once

#include <QAbstractScrollArea>
#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPixmap>
#include <QScrollArea>
#include <QScrollBar>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QWheelEvent>
#include <QWidget>

#include <functional>
#include <string>

QString GuiStyleSheet();
QFrame* MakeCard(const QString& title, const QString& hint, QWidget* control);
QWidget* MakePage();
QScrollArea* MakeScroll(QWidget* page);
void ApplyRulerScrollBars(QAbstractScrollArea* area);
QString FindProviderIconPath(const QString& providerId);
QPixmap LoadProviderPixmap(const QString& providerId, int size);
QLabel* MakeProviderIcon(const QString& providerId, int size);
QString ProviderSignupUrl(const std::string& providerId);

class RulerPicker : public QWidget {
 public:
  explicit RulerPicker(QWidget* parent = nullptr);
  void SetItems(const QStringList& labels, const QStringList& values);
  void SetCurrentValue(const QString& value);
  QString CurrentValue() const;
  int CurrentIndex() const;
  void SetChangeHandler(std::function<void(int)> handler);
  QSize sizeHint() const override;

 protected:
  void paintEvent(QPaintEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void wheelEvent(QWheelEvent* event) override;

 private:
  int IndexAt(int x) const;
  void SetIndex(int index, bool notify);

  QStringList labels_;
  QStringList values_;
  int index_ = 0;
  std::function<void(int)> handler_;
};

class RulerScrollBar : public QScrollBar {
 public:
  explicit RulerScrollBar(Qt::Orientation orientation, QWidget* parent = nullptr);
  QSize sizeHint() const override;

 protected:
  void paintEvent(QPaintEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;
  void mouseReleaseEvent(QMouseEvent* event) override;
  void wheelEvent(QWheelEvent* event) override;

 private:
  void SetValueFromPos(int pos);
  int TrackStart() const;
  int TrackEnd() const;

  bool dragging_ = false;
};
