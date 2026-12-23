#pragma once
#include "document.h"
#include <QWidget>
#include <functional>

class QScrollBar;
namespace spr {
class Timeline : public QWidget {
public:
  explicit Timeline(State &);
  void refresh();
  void setCellWidth(int);
  std::function<void(int frame, int layer)> select;
  std::function<void(int layer)> toggleVisibility, toggleLock;
  std::function<void(int layer, QString name)> renameLayer;
  std::function<void(int layer, int opacity)> opacityChanged;
  int currentRow() const { return state.frame; }
  int count() const { return int(state.doc.frames.size()); }
  void setCurrentRow(int);

private:
  State &state;
  QScrollBar *horizontal, *vertical;
  int column = 92, labels = 390;
  int lastFrame = -1, lastLayer = -1;
  bool dragging = false, collapsed = false;
  int slider = -1, pendingOpacity = 0;
  int layerCount() const { return int(state.doc.layers.size()); }
  int layerAt(int y) const;
  int frameAt(int x) const;
  int sliderValue(int x) const;
  void rename(int);
  void layoutBars(bool reveal);
  void paintEvent(QPaintEvent *) override;
  void resizeEvent(QResizeEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;
  void mouseDoubleClickEvent(QMouseEvent *) override;
  void wheelEvent(QWheelEvent *) override;
  void keyPressEvent(QKeyEvent *) override;
  bool event(QEvent *) override;
};
} // namespace spr
