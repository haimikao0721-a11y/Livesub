#pragma once

#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPixmap>
#include <QScrollArea>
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
