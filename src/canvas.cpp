#include "canvas.h"
#include "language.h"
#include <cmath>
namespace spr {
static constexpr int minZoom = 1, maxZoom = 96, rulerSize = 22;
Canvas::Canvas(State &state) : s(state) {
  setObjectName("canvas");
  setMinimumSize(160, 120);
  setAttribute(Qt::WA_OpaquePaintEvent);
  setCursor(Qt::CrossCursor);
  setMouseTracking(true);
}
QPoint Canvas::origin() const {
  return QPoint((width() - s.doc.w * zoom) / 2,
                (height() - s.doc.h * zoom) / 2) +
         pan;
}
Point Canvas::pixel(QPoint pos) const {
  auto p = pos - origin();
  return {int(floor(double(p.x()) / zoom)), int(floor(double(p.y()) / zoom))};
}
bool Canvas::inside(Point p) const {
  return p.x >= 0 && p.y >= 0 && p.x < s.doc.w && p.y < s.doc.h;
}
bool Canvas::allowed(Point p) const {
  return inside(p) && (selection.isEmpty() || selection.contains(p.x, p.y));
}
Canvas::View Canvas::view() const { return {zoom, pan, selection}; }
void Canvas::setView(const View &v) {
  zoom = std::clamp(v.zoom, minZoom, maxZoom);
  pan = v.pan;
  selection = v.selection;
  ++viewVersion;
  update();
  if (scaled)
    scaled();
}
void Canvas::clampView() {
  const int oldZoom = zoom;
  const QPoint oldPan = pan;
  const QRect oldSelection = selection;
  zoom = std::clamp(zoom, minZoom, maxZoom);
  const QRect bounds(0, 0, s.doc.w, s.doc.h);
  selection = selection.isEmpty() ? QRect{} : selection.intersected(bounds);
  if (selection.isEmpty())
    selection = {};
  const QRect viewport = rect().adjusted(rulerSize, rulerSize, 0, 0);
  if (!viewport.isEmpty() && s.doc.w > 0 && s.doc.h > 0) {
    const QPoint base((width() - s.doc.w * zoom) / 2,
                      (height() - s.doc.h * zoom) / 2);
    const int cw = s.doc.w * zoom;
    const int ch = s.doc.h * zoom;
    const QPoint pos = base + pan;
    const int x =
        std::clamp(pos.x(), viewport.left() + 1 - cw, viewport.right());
    const int y =
        std::clamp(pos.y(), viewport.top() + 1 - ch, viewport.bottom());
    pan = QPoint(x, y) - base;
  }
  if (zoom != oldZoom || pan != oldPan || selection != oldSelection)
    ++viewVersion;
  update();
  if (scaled)
    scaled();
}
void Canvas::fit() {
  zoom =
      std::clamp(std::min((width() - 64) / s.doc.w, (height() - 64) / s.doc.h),
                 minZoom, maxZoom);
  pan = {};
  ++viewVersion;
  update();
  if (scaled)
    scaled();
}
void Canvas::scale(int delta, QPoint center) {
  int z = std::clamp(zoom + delta, minZoom, maxZoom);
  if (z == zoom)
    return;
  auto pos = center - (center - origin()) * double(z) / zoom;
  zoom = z;
  pan += pos - origin();
  ++viewVersion;
  update();
  if (scaled)
    scaled();
}
void Canvas::refresh() {
  image = spr::render(s.doc, s.frame);
  prev = {};
  next = {};
  if (onion && !playing) {
    auto ghosts = [&](int direction, int count, QColor tint) {
      QImage merged;
      for (int n = std::min(count, int(s.doc.frames.size())); n >= 1; --n) {
        int i = s.frame + n * direction;
        if (i < 0 || i >= int(s.doc.frames.size()))
          continue;
        auto frame = spr::render(s.doc, i);
        if (onionTint) {
          QPainter p(&frame);
          p.setCompositionMode(QPainter::CompositionMode_SourceAtop);
          p.fillRect(frame.rect(), tint);
        }
        if (merged.isNull()) {
          merged = QImage(frame.size(), QImage::Format_ARGB32_Premultiplied);
          merged.fill(0);
        }
        QPainter p(&merged);
        p.setOpacity(1.0 / n);
        p.drawImage(0, 0, frame);
      }
      return merged;
    };
    prev = ghosts(-1, onionBefore, QColor(244, 75, 84, 165));
    next = ghosts(1, onionAfter, QColor(50, 140, 255, 165));
  }
  update();
}
void Canvas::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.fillRect(rect(), QColor("#202020"));
  QRect area(origin(), QSize(s.doc.w * zoom, s.doc.h * zoom));
  const int ruler = 22;
  QRect viewport = rect().adjusted(ruler, ruler, 0, 0);
  p.fillRect(0, 0, width(), ruler, QColor("#252525"));
  p.fillRect(0, ruler, ruler, height() - ruler, QColor("#252525"));
  p.setPen(QColor("#484848"));
  p.drawLine(0, ruler - 1, width(), ruler - 1);
  p.drawLine(ruler - 1, 0, ruler - 1, height());
  auto f = p.font();
  f.setPixelSize(11);
  p.setFont(f);
  int step = 1;
  while (step * zoom < 5)
    step *= 2;
  for (int axis : {0, 1}) {
    const int n = axis ? s.doc.h : s.doc.w;
    for (int i = 0; i <= n; i += step) {
      int v = (axis ? area.y() : area.x()) + i * zoom;
      if (v < ruler)
        continue;
      bool major = (i % (step * 8) == 0);
      int len = major ? 7 : 4;
      p.setPen(QColor("#676767"));
      if (axis)
        p.drawLine(ruler - len, v, ruler - 1, v);
      else
        p.drawLine(v, ruler - len, v, ruler - 1);
      if (major) {
        p.setPen(QColor("#cacaca"));
        if (axis)
          p.drawText(QRect(0, v - 7, 19, 14), Qt::AlignCenter,
                     QString::number(i));
        else
          p.drawText(QRect(v - 20, 0, 40, 15), Qt::AlignCenter,
                     QString::number(i));
      }
    }
  }
  p.setClipRect(viewport);
  p.setPen(QColor("#050505"));
  p.drawRect(area.adjusted(-1, -1, 0, 0));
  auto clip = area.intersected(viewport);
  if (clip.isEmpty())
    return;
  p.setClipRect(clip);
  int edge = std::clamp(std::min(s.doc.w, s.doc.h) / 8, 1, 8) * zoom;
  if (checker.width() != edge * 2) {
    checker = QPixmap(edge * 2, edge * 2);
    checker.fill(QColor("#737373"));
    QPainter t(&checker);
    t.fillRect(0, 0, edge, edge, QColor("#999999"));
    t.fillRect(edge, edge, edge, edge, QColor("#999999"));
  }
  p.drawTiledPixmap(clip, checker, clip.topLeft() - area.topLeft());
  // Limit source and destination extents to avoid overflowing the raster
  // painter on a 2048 px document zoomed to 9600%.
  auto first = pixel(clip.topLeft()), last = pixel(clip.bottomRight());
  QRect src(QPoint(first.x, first.y), QPoint(last.x, last.y));
  auto screen = [&](QRect r) {
    return QRect(area.topLeft() + r.topLeft() * zoom, r.size() * zoom);
  };
  const auto dest = screen(src);
  p.setRenderHint(QPainter::SmoothPixmapTransform, false);
  p.setOpacity(0.26);
  if (!prev.isNull())
    p.drawImage(dest, prev, src);
  if (!next.isNull())
    p.drawImage(dest, next, src);
  p.setOpacity(1);
  p.drawImage(dest, image, src);
  if (!shape.isNull()) {
    if (!mirrorX && !mirrorY) {
      QRect part = shapeBounds.intersected(src);
      if (!selection.isEmpty())
        part = part.intersected(selection);
      if (!part.isEmpty())
        p.drawImage(screen(part), shape,
                    part.translated(-shapeBounds.topLeft()));
    } else {
      auto axisSpans = [](int lo, int hi, int size, bool mirrored,
                          std::array<std::pair<int, int>, 2> &spans) {
        if (!mirrored) {
          spans[0] = {lo, hi};
          return 1;
        }
        const int mlo = size - 1 - hi;
        const int mhi = size - 1 - lo;
        if (lo <= mhi && mlo <= hi) {
          spans[0] = {std::min(lo, mlo), std::max(hi, mhi)};
          return 1;
        }
        spans[0] = {lo, hi};
        spans[1] = {mlo, mhi};
        return 2;
      };
      std::array<std::pair<int, int>, 2> xs, ys;
      const int nx = axisSpans(shapeBounds.left(), shapeBounds.right(), s.doc.w,
                               mirrorX, xs);
      const int ny = axisSpans(shapeBounds.top(), shapeBounds.bottom(), s.doc.h,
                               mirrorY, ys);
      const int sx0 = shapeBounds.left();
      const int sy0 = shapeBounds.top();
      for (int iy = 0; iy < ny; ++iy) {
        for (int ix = 0; ix < nx; ++ix) {
          QRect part = QRect(QPoint(xs[ix].first, ys[iy].first),
                             QPoint(xs[ix].second, ys[iy].second))
                           .intersected(src);
          if (!selection.isEmpty())
            part = part.intersected(selection);
          if (part.isEmpty())
            continue;
          QImage preview(part.size(), QImage::Format_ARGB32);
          preview.fill(0);
          for (int y = part.top(); y <= part.bottom(); ++y) {
            auto *dst =
                reinterpret_cast<QRgb *>(preview.scanLine(y - part.top()));
            for (int x = part.left(); x <= part.right(); ++x) {
              std::array<Point, 4> pts;
              const int count = mirroredPoints({x, y}, pts);
              for (int k = 0; k < count; ++k) {
                if (!shapeBounds.contains(pts[k].x, pts[k].y))
                  continue;
                const auto *line = reinterpret_cast<const QRgb *>(
                    shape.constScanLine(pts[k].y - sy0));
                if (qAlpha(line[pts[k].x - sx0])) {
                  dst[x - part.left()] = color;
                  break;
                }
              }
            }
          }
          p.drawImage(screen(part), preview);
        }
      }
    }
  }
  auto lines = [&](int step, QColor ink) {
    p.setPen(QPen(ink, 0));
    for (int i = std::max(1, (first.x + step - 1) / step) * step; i <= last.x;
         i += step) {
      int x = area.x() + i * zoom;
      p.drawLine(x, clip.top(), x, clip.bottom());
    }
    for (int i = std::max(1, (first.y + step - 1) / step) * step; i <= last.y;
         i += step) {
      int y = area.y() + i * zoom;
      p.drawLine(clip.left(), y, clip.right(), y);
    }
  };
  if (grid && zoom >= 5)
    lines(1, QColor(255, 255, 255, 22));
  if (tileGrid)
    lines(std::max(1, tileSize), QColor(90, 161, 255, 180));
  if (!playing && inside(hover) && zoom >= 4 &&
      (tool == Pen || tool == Erase)) {
    int n = std::clamp(brushSize, 1, 256);
    auto outline = screen(QRect(hover.x - n / 2, hover.y - n / 2, n, n))
                       .adjusted(0, 0, -1, -1);
    p.setPen(QPen(Qt::black, 3));
    p.drawRect(outline);
    p.setPen(QPen(Qt::white, 1));
    p.drawRect(outline);
  }
  if (!selection.isEmpty()) {
    auto r = screen(selection).adjusted(0, 0, -1, -1);
    p.setPen(QPen(Qt::black, 0));
    p.drawRect(r);
    p.setPen(QPen(Qt::white, 0, Qt::DashLine));
    p.drawRect(r);
  }
}
int Canvas::mirroredPoints(Point p, std::array<Point, 4> &out) const {
  int count = 0;
  const int mx = s.doc.w - 1 - p.x;
  const int my = s.doc.h - 1 - p.y;
  out[count++] = p;
  if (mirrorX && mx != p.x)
    out[count++] = {mx, p.y};
  if (mirrorY && my != p.y)
    out[count++] = {p.x, my};
  if (mirrorX && mirrorY && mx != p.x && my != p.y)
    out[count++] = {mx, my};
  return count;
}
void Canvas::put(Point a, bool restore) {
  auto paint = [&](Point q) {
    if (!allowed(q))
      return;
    Pixel old = s.cel().get(q.x, q.y);
    Pixel base = before.get(q.x, q.y);
    Pixel ink = restore ? base : (tool == Erase ? 0 : color);
    if (old == ink)
      return;
    if (old != base)
      changedPixels--;
    if (ink != base)
      changedPixels++;
    s.cel().set(q.x, q.y, ink);
    image.setPixel(q.x, q.y, s.doc.composite(s.frame, q.x, q.y));
  };
  int n = (tool == Erase || tool == Pen) ? std::clamp(brushSize, 1, 256) : 1;
  for (int j = 0; j < n; j++)
    for (int i = 0; i < n; i++) {
      int x = a.x + i - n / 2, y = a.y + j - n / 2;
      if (tool == Pen && dither && ((x + y) & 1) != (dither - 1))
        continue;
      std::array<Point, 4> pts;
      const int count = mirroredPoints({x, y}, pts);
      for (int k = 0; k < count; ++k)
        paint(pts[k]);
    }
}
static QRect dragBounds(QPoint a, QPoint b) {
  return QRect(QPoint(std::min(a.x(), b.x()), std::min(a.y(), b.y())),
               QPoint(std::max(a.x(), b.x()), std::max(a.y(), b.y())));
}
void Canvas::makeShape(Point t) {
  int n = std::clamp(brushSize, 1, 256);
  QPoint a(start.x, start.y), b(t.x, t.y);
  shapeBounds =
      dragBounds(a, b).adjusted(-n, -n, n, n).intersected(image.rect());
  shape = QImage(shapeBounds.size(), QImage::Format_ARGB32);
  shape.fill(0);
  QPainter p(&shape);
  p.translate(-shapeBounds.topLeft());
  QColor ink = QColor::fromRgba(color);
  p.setPen(QPen(ink, n, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
  if (filled)
    p.setBrush(ink);
  if (a == b)
    p.drawPoint(a);
  else if (tool == Line || a.x() == b.x() || a.y() == b.y())
    p.drawLine(a, b);
  else {
    auto r = dragBounds(a, b).adjusted(0, 0, -1, -1);
    if (tool == Rect)
      p.drawRect(r);
    else
      p.drawEllipse(r);
  }
}
void Canvas::extend(Point t) {
  t.x = std::clamp(t.x, 0, s.doc.w - 1);
  t.y = std::clamp(t.y, 0, s.doc.h - 1);
  if (selecting) {
    QPoint a(start.x, start.y), b(t.x, t.y);
    selection = dragBounds(a, b);
    ++viewVersion;
    if (selectionChanged)
      selectionChanged();
  } else if (tool == Line || tool == Rect || tool == Ellipse) {
    makeShape(t);
  } else {
    if (!path.empty() && path.back() == t)
      return;
    auto count = path.size();
    Point old = count ? path.back() : t;
    stroke(path, t, perfect && tool == Pen && brushSize == 1);
    if (count && path[count - 1] != old)
      put(old, true);
    for (size_t i = count ? count - 1 : 0; i < path.size(); ++i)
      put(path[i]);
  }
  update();
}
void Canvas::bucket(Point a) {
  Pixel src = s.cel().get(a.x, a.y);
  if (!tolerance && src == color)
    return;
  int w = s.doc.w, h = s.doc.h;
  bool edited = false;
  auto write = [&](int x, int y) {
    if (s.cel().get(x, y) == color)
      return;
    if (!edited) {
      if (begin)
        begin();
      edited = true;
    }
    s.cel().set(x, y, color);
  };
  auto matches = [&](int x, int y) {
    Pixel q = s.cel().get(x, y);
    for (int k = 0; k < 32; k += 8)
      if (abs(int((q >> k) & 255) - int((src >> k) & 255)) > tolerance)
        return false;
    return true;
  };
  if (!contiguous) {
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++)
        if (allowed({x, y}) && matches(x, y))
          write(x, y);
  } else if (!tolerance && selection.isEmpty()) {
    if (begin)
      begin();
    fill(s.cel(), w, h, a, color);
    edited = true;
  } else {
    QBitArray seen(w * h);
    std::vector<Point> todo;
    auto add = [&](int x, int y) {
      if (!allowed({x, y}) || seen.testBit(y * w + x))
        return;
      seen.setBit(y * w + x);
      if (matches(x, y))
        todo.push_back({x, y});
    };
    add(a.x, a.y);
    while (!todo.empty()) {
      auto [x, y] = todo.back();
      todo.pop_back();
      write(x, y);
      add(x - 1, y);
      add(x + 1, y);
      add(x, y - 1);
      add(x, y + 1);
    }
  }
  if (!edited)
    return;
  if (changed)
    changed();
  else
    refresh();
}
void Canvas::mousePressEvent(QMouseEvent *e) {
  if (panning || painting || selecting || playing)
    return;
  if (e->button() == Qt::MiddleButton || tool == Hand) {
    panning = true;
    anchor = e->pos() - pan;
    return;
  }
  auto a = pixel(e->pos());
  if (tool == Select && (!inside(a) || e->button() == Qt::RightButton)) {
    selection = {};
    ++viewVersion;
    if (selectionChanged)
      selectionChanged();
    update();
    return;
  }
  if (!inside(a) || e->pos().x() < 22 || e->pos().y() < 22)
    return;
  if (tool == Picker || e->button() == Qt::RightButton ||
      e->modifiers().testFlag(Qt::AltModifier)) {
    color = image.pixel(a.x, a.y);
    if (picked)
      picked();
    return;
  }
  start = a;
  if (tool == Select) {
    selecting = true;
    extend(a);
    return;
  }
  auto &l = s.doc.layers[s.layer];
  if (!l.visible || l.locked) {
    if (info)
      info(l.locked ? tr2("Locked layer", "Katman kilitli")
                    : tr2("Hidden layer", "Katman gizli"));
    return;
  }
  if (!allowed(a))
    return;
  if (tool == Bucket) {
    bucket(a);
    return;
  }
  painting = true;
  before = s.cel();
  changedPixels = 0;
  path.clear();
  extend(a);
}
void Canvas::mouseMoveEvent(QMouseEvent *e) {
  if (panning) {
    pan = e->pos() - anchor;
    ++viewVersion;
    update();
    return;
  }
  auto a = pixel(e->pos());
  if (painting || selecting)
    extend(a);
  if (inside(a) && e->pos().x() >= 22 && e->pos().y() >= 22) {
    if (a != hover) {
      hover = a;
      update();
    }
    if (info)
      info(QString("X: %1  Y: %2").arg(a.x).arg(a.y));
    if (hovered)
      hovered(a, image.pixel(a.x, a.y));
  } else
    leaveEvent(nullptr);
}
void Canvas::leaveEvent(QEvent *) {
  if (hover.x >= 0) {
    hover = {-1, -1};
    update();
  }
  if (info)
    info("X: --  Y: --");
  if (hovered)
    hovered({-1, -1}, 0);
}
void Canvas::finish() {
  panning = false;
  selecting = false;
  if (!painting)
    return;
  painting = false;
  if (!shape.isNull()) {
    for (int y = 0; y < shape.height(); y++)
      for (int x = 0; x < shape.width(); x++)
        if (qAlpha(shape.pixel(x, y)))
          put({x + shapeBounds.left(), y + shapeBounds.top()});
    shape = {};
  }
  bool edited = changedPixels != 0;
  // Swap so begin() checkpoints the pre-stroke cel without copying.
  std::swap(s.cel(), before);
  if (edited) {
    if (begin)
      begin();
    std::swap(s.cel(), before);
  }
  before = Cel(1, 1);
  changedPixels = 0;
  if (edited) {
    if (changed)
      changed();
    else
      refresh();
  } else
    update();
}
void Canvas::mouseReleaseEvent(QMouseEvent *e) {
  if (painting || selecting)
    extend(pixel(e->pos()));
  finish();
}
void Canvas::wheelEvent(QWheelEvent *e) {
  if (!painting && !selecting && e->angleDelta().y())
    scale(e->angleDelta().y() > 0 ? 1 : -1, e->position().toPoint());
}
} // namespace spr
