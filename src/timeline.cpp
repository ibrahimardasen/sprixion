#include "timeline.h"
#include "language.h"
#include <QHelpEvent>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QToolTip>

namespace spr {
namespace {
constexpr int row = 25, tags = 25, ruler = 26, groupY = tags + ruler,
              header = groupY + row, bar = 11;
const QColor text("#d5d5d5"), muted("#939393"), blue("#57a5f5"),
    line("#454545"), bg("#262626");
void icons(QPainter &p, int y, const Layer &layer) {
  p.save();
  p.translate(38, y);
  p.setRenderHint(QPainter::Antialiasing);
  QColor c = layer.visible ? text : muted;
  p.setPen(QPen(c, 1.4));
  QPainterPath eye;
  eye.moveTo(-8, 0);
  eye.quadTo(0, -10, 8, 0);
  eye.quadTo(0, 10, -8, 0);
  p.drawPath(eye);
  if (layer.visible) {
    p.setBrush(c);
    p.drawEllipse(QPointF(), 2.2, 2.2);
  } else
    p.drawLine(-8, 6, 8, -6);
  p.translate(23, 0);
  c = layer.locked ? blue : muted;
  p.setPen(QPen(c, 1.6));
  p.setBrush(Qt::NoBrush);
  QPainterPath shackle;
  shackle.moveTo(-3, -1);
  shackle.lineTo(-3, -4);
  shackle.cubicTo(-3, -8, 3, -8, 3, -4);
  if (layer.locked)
    shackle.lineTo(3, -1);
  p.drawPath(shackle);
  p.setBrush(c);
  p.drawRoundedRect(QRectF(-4.5, -1, 9, 7), 1, 1);
  p.setPen(Qt::NoPen);
  p.setBrush(bg);
  p.drawEllipse(QPointF(0, 2), 1.3, 1.3);
  p.restore();
}
void revealIndex(QScrollBar *scroll, int index) {
  scroll->setValue(
      std::clamp(scroll->value(), index - scroll->pageStep() + 1, index));
}
} // namespace
Timeline::Timeline(State &s)
    : state(s), horizontal(new QScrollBar(Qt::Horizontal, this)),
      vertical(new QScrollBar(Qt::Vertical, this)) {
  setObjectName("frames");
  setAccessibleName(tr2("Layers and frames", "Katmanlar ve kareler"));
  setFocusPolicy(Qt::StrongFocus);
  setMinimumSize(300, header + row + bar);
  setMouseTracking(true);
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  for (auto *scroll : {horizontal, vertical}) {
    scroll->setStyleSheet(
        "QScrollBar{background:#252525;border:0;margin:1px} "
        "QScrollBar::handle{background:#505050;border-radius:4px;min-width:"
        "18px;min-height:18px} QScrollBar::handle:hover{background:#666} "
        "QScrollBar::add-line,QScrollBar::sub-line{width:0;height:0} "
        "QScrollBar::add-page,QScrollBar::sub-page{background:none}");
    connect(scroll, &QScrollBar::valueChanged, this, [this] { update(); });
  }
  refresh();
}
void Timeline::layoutBars(bool reveal) {
  labels = std::clamp(width() * 26 / 100, 200, std::min(520, width() - 48));
  int w = width() - labels, h = height() - header;
  bool bottom = w < count() * column;
  bool right = !collapsed && h - (bottom ? bar : 0) < layerCount() * row;
  if (right)
    w -= bar;
  bottom = w < count() * column;
  if (bottom)
    h -= bar;
  horizontal->setGeometry(labels, height() - bar, w, bar);
  vertical->setGeometry(width() - bar, header, bar, h);
  horizontal->setVisible(bottom);
  vertical->setVisible(right);
  horizontal->setPageStep(std::max(1, w / column));
  vertical->setPageStep(std::max(1, h / row));
  horizontal->setRange(0, std::max(0, count() - horizontal->pageStep()));
  vertical->setRange(0, std::max(0, layerCount() - vertical->pageStep()));
  if (reveal || lastFrame != state.frame)
    revealIndex(horizontal, state.frame);
  if (reveal || lastLayer != state.layer)
    revealIndex(vertical, layerCount() - 1 - state.layer);
  lastFrame = state.frame;
  lastLayer = state.layer;
}
void Timeline::setCellWidth(int w) {
  column = std::clamp(w, 24, 180);
  layoutBars(true);
  update();
}
void Timeline::resizeEvent(QResizeEvent *) { layoutBars(true); }
void Timeline::refresh() {
  layoutBars(false);
  update();
}
void Timeline::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.fillRect(rect(), bg);
  auto font = this->font();
  font.setPixelSize(14);
  p.setFont(font);
  const auto &frames = state.doc.frames;
  int first = horizontal->value();
  int end = std::min(count(), first + (width() - labels + column - 1) / column);
  auto left = [&](int i) { return labels + (i - first) * column; };
  // Tag boundaries are derived from the contiguous tagged frames.
  for (int i = 0; i < end;) {
    int stop = i + 1;
    while (stop < count() && frames[stop].tag == frames[i].tag)
      ++stop;
    if (!frames[i].tag.empty() && stop > first) {
      int x = left(std::max(i, first)), w = std::min(width(), left(stop)) - x;
      auto name =
          QString::fromStdString(frames[i].tag) + QString(": %1").arg(i + 1);
      if (stop > i + 1)
        name += QString("–%1").arg(stop);
      p.setPen(muted);
      p.drawText(QRect(x + 8, 0, w - 10, tags),
                 Qt::AlignVCenter | Qt::AlignLeft,
                 p.fontMetrics().elidedText(name, Qt::ElideRight,
                                            std::max(0, w - 10)));
      int start = x + 16 + p.fontMetrics().horizontalAdvance(name);
      if (start < x + w - 6) {
        p.setPen(line);
        p.drawLine(start, tags / 2, x + w - 6, tags / 2);
        p.drawLine(x + w - 6, 7, x + w - 6, 18);
      }
    }
    i = stop;
  }
  p.setPen(text);
  p.drawText(QRect(9, 0, 90, groupY), Qt::AlignVCenter | Qt::AlignLeft,
             tr2("Layer", "Katman"));
  p.drawText(QRect(labels - 87, 0, 87, groupY), Qt::AlignCenter,
             tr2("Opacity", "Opaklık"));
  p.setPen(line);
  p.drawLine(labels, tags, width(), tags);
  p.drawLine(0, groupY, width(), groupY);
  p.drawLine(0, header - 1, width(), header - 1);
  p.fillRect(labels, groupY + 1, width() - labels, row - 2,
             QBrush(QColor("#393939"), Qt::BDiagPattern));
  p.setPen(text);
  p.drawText(QRect(7, groupY, 18, row), Qt::AlignCenter, collapsed ? "▸" : "▾");
  p.fillRect(29, groupY + 9, 16, 10, text);
  p.fillRect(29, groupY + 6, 7, 4, text);
  p.drawText(QRect(52, groupY, labels - 52, row),
             Qt::AlignVCenter | Qt::AlignLeft, tr2("Animation", "Animasyon"));
  int bottom =
      collapsed ? header
                : std::min(height(),
                           header + row * (layerCount() - vertical->value()));
  for (int i = first; left(i) < width(); ++i) {
    int x = left(i), mid = x + column / 2;
    p.setPen(line);
    p.drawLine(x, tags, x, bottom);
    for (int t = mid - 10; t < x + column - 4; t += 10)
      if (t > x + 2)
        p.drawLine(t, groupY - 4, t, groupY);
    if (i == state.frame) {
      p.fillRect(x + 1, tags + 1, column - 1, bottom - tags - 2,
                 QColor(65, 130, 201, 48));
      p.setPen(blue);
      p.drawRoundedRect(QRect(x, tags + 1, column, bottom - tags - 2), 3, 3);
      p.drawLine(mid, tags, mid, bottom - 1);
      int r = std::min(13, column / 2 - 1);
      p.setBrush(blue);
      p.drawPolygon(QPolygon({{mid - r, tags + 2},
                              {mid + r, tags + 2},
                              {mid + r, groupY - 6},
                              {mid, groupY + 2},
                              {mid - r, groupY - 6}}));
      p.setBrush(Qt::NoBrush);
      p.setPen(Qt::black);
    } else
      p.setPen(i < count() ? text : muted);
    p.drawText(QRect(x, tags, column, ruler - 2), Qt::AlignCenter,
               QString::number(i + 1));
  }
  p.setPen(line);
  p.drawLine(labels - 1, 0, labels, height());
  if (collapsed)
    return;
  for (int n = vertical->value(), y = header; n < layerCount() && y < height();
       ++n, y += row) {
    int l = layerCount() - 1 - n;
    auto &layer = state.doc.layers[l];
    int mid = y + row / 2;
    bool active = l == state.layer;
    if (active)
      p.fillRect(0, y, width(), row, QColor(71, 139, 213, 50));
    p.setPen(active ? blue : line);
    p.drawLine(0, y + row - 1, width(), y + row - 1);
    if (active)
      p.drawLine(0, y, width(), y);
    p.setPen(QColor("#656565"));
    p.drawLine(14, y, 14, n == layerCount() - 1 ? mid : y + row);
    p.drawLine(14, mid, 25, mid);
    icons(p, mid, layer);
    p.setPen(layer.visible ? text : muted);
    p.drawText(QRect(76, y, labels - 170, row),
               Qt::AlignLeft | Qt::AlignVCenter,
               p.fontMetrics().elidedText(QString::fromStdString(layer.name),
                                          Qt::ElideRight, labels - 170));
    int alpha = slider == l ? pendingOpacity : layer.opacity;
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    int sx = labels - 76, knob = sx + qRound(alpha * 62. / 255);
    p.setPen(QPen(QColor("#545454"), 6, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(sx, mid, sx + 62, mid);
    p.setPen(QPen(layer.visible ? QColor("#aaaaad") : QColor("#666666"), 6,
                  Qt::SolidLine, Qt::RoundCap));
    p.drawLine(sx, mid, knob, mid);
    p.setPen(QColor("#222222"));
    p.setBrush(slider == l ? blue : muted);
    p.drawEllipse(QPoint(knob, mid), 6, 6);
    p.restore();
    if (slider == l) {
      p.setPen(text);
      p.drawText(QRect(labels - 130, y, 46, row), Qt::AlignCenter,
                 QString::number(qRound(alpha / 2.55)) + "%");
    }
    for (int i = first; i < end; i++) {
      int x = left(i);
      if (active && i == state.frame) {
        p.setPen(QColor("#aed5ff"));
        p.drawRoundedRect(QRect(x + 1, y, column - 2, row - 1), 3, 3);
      }
      bool empty = frames[i].cells[l].empty();
      auto dot = layer.visible ? QColor("#b9b9bb") : QColor("#686868");
      p.setRenderHint(QPainter::Antialiasing);
      p.setPen(QPen(dot, 1.1));
      p.setBrush(empty ? QBrush(Qt::NoBrush) : QBrush(dot));
      const int centerX = x + column / 2;
      p.drawEllipse(QPointF(centerX, mid), 5, 5);
      p.setBrush(Qt::NoBrush);
      p.setRenderHint(QPainter::Antialiasing, false);
    }
  }
}
int Timeline::frameAt(int x) const {
  if (x < labels)
    return -1;
  int index = (x - labels) / column + horizontal->value();
  return index < count() ? index : -1;
}
int Timeline::layerAt(int y) const {
  if (collapsed || y < header)
    return -1;
  return layerCount() - 1 - vertical->value() - (y - header) / row;
}
int Timeline::sliderValue(int x) const {
  return std::clamp(qRound((x - (labels - 76)) * 255. / 62), 0, 255);
}
void Timeline::setCurrentRow(int index) {
  if (select && index >= 0 && index < count())
    select(index, state.layer);
}
void Timeline::mousePressEvent(QMouseEvent *e) {
  if (e->button() != Qt::LeftButton)
    return;
  int x = e->pos().x(), y = e->pos().y(), l = layerAt(y), i = frameAt(x);
  if (x < labels) {
    if (y >= groupY && y < header) {
      collapsed = !collapsed;
      refresh();
      return;
    }
    if (l < 0)
      return;
    if (x >= 26 && x < 50 && toggleVisibility)
      toggleVisibility(l);
    else if (x >= 50 && x < 73 && toggleLock)
      toggleLock(l);
    else if (x >= labels - 83 && x < labels - 4) {
      slider = l;
      pendingOpacity = sliderValue(x);
      update();
    } else if (select)
      select(state.frame, l);
    return;
  }
  if (i >= 0 && select) {
    dragging = true;
    select(i, l >= 0 ? l : state.layer);
  }
}
void Timeline::mouseMoveEvent(QMouseEvent *e) {
  int x = e->pos().x();
  if (slider >= 0) {
    pendingOpacity = sliderValue(x);
    update();
    return;
  }
  int i = frameAt(x);
  if (dragging && i >= 0 && i != state.frame)
    setCurrentRow(i);
  else if (!dragging) {
    bool onSlider =
        layerAt(e->pos().y()) >= 0 && x >= labels - 83 && x < labels - 4;
    setCursor(onSlider ? Qt::SizeHorCursor : Qt::ArrowCursor);
  }
}
void Timeline::mouseReleaseEvent(QMouseEvent *e) {
  if (e->button() != Qt::LeftButton)
    return;
  dragging = false;
  if (slider >= 0) {
    int index = slider;
    slider = -1;
    pendingOpacity = sliderValue(e->pos().x());
    if (index < layerCount() &&
        state.doc.layers[index].opacity != pendingOpacity && opacityChanged)
      opacityChanged(index, pendingOpacity);
    update();
  }
}
void Timeline::rename(int i) {
  if (!renameLayer || i < 0 || i >= layerCount())
    return;
  bool ok = false;
  QString name = QInputDialog::getText(
      this, tr2("Rename layer", "Katmanı yeniden adlandır"),
      tr2("Layer name", "Katman adı"), QLineEdit::Normal,
      QString::fromStdString(state.doc.layers[i].name), &ok);
  if (ok && !name.trimmed().isEmpty())
    renameLayer(i, name.trimmed().left(256));
}
void Timeline::mouseDoubleClickEvent(QMouseEvent *e) {
  int x = e->pos().x();
  if (e->button() == Qt::LeftButton && x >= 73 && x < labels - 83)
    rename(layerAt(e->pos().y()));
}
void Timeline::wheelEvent(QWheelEvent *e) {
  auto *scroll =
      (vertical->isVisible() && !e->modifiers().testFlag(Qt::ShiftModifier) &&
       !e->angleDelta().x())
          ? vertical
          : horizontal;
  int delta = e->angleDelta().x() ? e->angleDelta().x() : e->angleDelta().y();
  if (delta)
    scroll->setValue(scroll->value() - (delta > 0 ? 1 : -1));
  e->accept();
}
void Timeline::keyPressEvent(QKeyEvent *e) {
  if (e->modifiers() != Qt::NoModifier) {
    QWidget::keyPressEvent(e);
    return;
  }
  switch (e->key()) {
  case Qt::Key_Left:
    setCurrentRow(state.frame - 1);
    break;
  case Qt::Key_Right:
    setCurrentRow(state.frame + 1);
    break;
  case Qt::Key_Home:
    setCurrentRow(0);
    break;
  case Qt::Key_End:
    setCurrentRow(count() - 1);
    break;
  case Qt::Key_Up:
    if (select && state.layer + 1 < layerCount())
      select(state.frame, state.layer + 1);
    break;
  case Qt::Key_Down:
    if (select && state.layer > 0)
      select(state.frame, state.layer - 1);
    break;
  case Qt::Key_F2:
    rename(state.layer);
    break;
  default:
    QWidget::keyPressEvent(e);
  }
}
bool Timeline::event(QEvent *e) {
  if (e->type() == QEvent::ToolTip) {
    auto *help = static_cast<QHelpEvent *>(e);
    int x = help->x(), y = help->y(), i = frameAt(x), l = layerAt(y);
    QString tip;
    if (i >= 0)
      tip = tr2("Frame %1  ·  %2 ms", "Kare %1  ·  %2 ms")
                .arg(i + 1)
                .arg(state.doc.frames[i].ms);
    else if (x < labels && y >= groupY && y < header)
      tip = tr2("Collapse / expand layers", "Katmanları daralt / genişlet");
    else if (l >= 0 && x < labels) {
      if (x < 50)
        tip = tr2("Toggle visibility", "Görünürlüğü değiştir");
      else if (x < 73)
        tip = tr2("Lock / unlock layer", "Katmanı kilitle / aç");
      else if (x < labels - 83)
        tip = tr2("Double-click to rename", "Adı değiştirmek için çift tıkla");
      else
        tip = tr2("Opacity %1%", "Opaklık %1%")
                  .arg(qRound(state.doc.layers[l].opacity / 2.55));
    }
    if (tip.isEmpty())
      QToolTip::hideText();
    else
      QToolTip::showText(help->globalPos(), tip, this);
    return true;
  }
  return QWidget::event(e);
}
} // namespace spr
