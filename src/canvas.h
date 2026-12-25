#pragma once
#include "files.h"
#include <QtWidgets>
#include <array>
namespace spr {
class Canvas : public QWidget {
public:
  explicit Canvas(State &);
  struct View {
    int zoom = 9;
    QPoint pan;
    QRect selection;
    bool operator==(const View &) const = default;
  };
  enum Tool {
    Pen,
    Erase,
    Bucket,
    Picker,
    Hand,
    Line,
    Rect,
    Ellipse,
    Select
  } tool = Pen;
  Pixel color = 0xff50deb9;
  bool grid = false, onion = true, perfect = true, playing = false;
  int zoom = 9;
  int brushSize = 1, dither = 0;
  bool filled = false, mirrorX = false, mirrorY = false, tileGrid = false;
  int tileSize = 16, tolerance = 0;
  bool contiguous = true;
  int onionBefore = 2, onionAfter = 1;
  bool onionTint = false;
  QImage prev, next;
  QRect selection;
  QPoint origin() const;
  View view() const;
  void setView(const View &);
  void clampView();
  uint64_t viewSerial() const { return viewVersion; }
  bool busy() const { return panning || painting || selecting; }
  void fit();
  void scale(int, QPoint);
  void refresh();
  void finish();
  std::function<void()> begin, changed, picked, scaled, selectionChanged;
  std::function<void(QString)> info;
  std::function<void(Point, Pixel)> hovered;

private:
  State &s;
  QPoint pan, anchor;
  uint64_t viewVersion = 0;
  bool panning = false, painting = false, selecting = false;
  std::vector<Point> path;
  Cel before{1, 1};
  size_t changedPixels = 0;
  QImage image, shape;
  QRect shapeBounds;
  Point start{}, hover{-1, -1};
  QPixmap checker;
  void extend(Point);
  void put(Point, bool restore = false);
  void makeShape(Point);
  void bucket(Point);
  int mirroredPoints(Point, std::array<Point, 4> &) const;
  Point pixel(QPoint pos) const;
  bool inside(Point) const;
  bool allowed(Point) const;
  void paintEvent(QPaintEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;
  void wheelEvent(QWheelEvent *) override;
  void leaveEvent(QEvent *) override;
};
} // namespace spr
