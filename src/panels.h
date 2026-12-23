#pragma once
#include "files.h"
#include <QtWidgets>
#include <functional>
namespace spr {
class PalettePanel : public QWidget {
public:
  PalettePanel();
  void setColor(Pixel);
  Pixel secondaryColor() const { return secondary.rgba(); }
  std::function<void(Pixel)> picked;

private:
  QColor current = QColor("#4EA1F3"), secondary = QColor("#241e36");
  int hue = 210;
  QLineEdit *hex;
  QSpinBox *hsv[3];
  QList<QColor> entries;
  int selected = -1;
  enum class Drag { None, Hue, SV } drag = Drag::None;
  QRect chips() const;
  QRect square() const;
  QRect hueBar() const;
  void paintEvent(QPaintEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void resizeEvent(QResizeEvent *) override;
  void editColor(bool back);
  void select(QColor);
  void sync();
};
class PreviewPanel : public QWidget {
public:
  PreviewPanel();
  void refresh(const Document &, int frame, bool playing);
  std::function<void()> togglePlay;

private:
  QImage image;
  QPushButton *play;
  QLabel *counter;
  bool expanded = false;
  void paintEvent(QPaintEvent *) override;
};
} // namespace spr
