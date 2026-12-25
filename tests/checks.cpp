#include "editor.h"
#include "language.h"
#include <QTest>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using namespace spr;

// Keep assertions active in Release builds, including the packaging jobs.
#define CHECK(expr)                                                            \
  do {                                                                         \
    if (!(expr))                                                               \
      throw std::runtime_error("checks.cpp:" + std::to_string(__LINE__) +      \
                               ": " #expr);                                    \
  } while (false)

void rejects(auto operation) {
  try {
    operation();
  } catch (const std::runtime_error &) {
    return;
  }
  throw std::runtime_error("Invalid input accepted");
}

constexpr Pixel red = 0xffff0000, blue = 0xff0000ff;

void drawing() {
  Cel c(65, 34);
  auto empty = c.bytes();
  c.set(64, 33, 0);
  CHECK(c.bytes() == empty);
  for (int y = 0; y < 34; ++y)
    c.set(32, y, red);
  auto original = c;
  fill(c, 65, 34, {64, 33}, blue);
  fill(c, 65, 34, {33, 0}, blue);
  for (int y = 0; y < 34; ++y)
    for (int x = 0; x < 65; ++x) {
      CHECK(c.get(x, y) == (x < 32 ? 0 : x == 32 ? red : blue));
      CHECK(original.get(x, y) == (x == 32 ? red : 0));
    }

  for (bool perfect : {false, true}) {
    std::vector<Point> path;
    for (Point p : std::array<Point, 4>{{{4, 5}, {3, 5}, {3, 4}, {3, 4}}})
      stroke(path, p, perfect);
    CHECK(path.size() == (perfect ? 2 : 3));
    CHECK(path.front() == (Point{4, 5}) && path.back() == (Point{3, 4}));
    stroke(path, {3, 0}, perfect);
    for (int y = 0; y < 5; y++)
      CHECK(path[path.size() - 1 - y] == (Point{3, y}));
  }
}

void layersAndFrames() {
  Document d(35, 33);
  d.frames[0].cells[0].set(32, 1, red);
  d.addFrame(0, true);
  d.addFrame(1, false);
  d.addLayer();
  CHECK(d.frames[0].id != d.frames[1].id);
  d.frames[1].cells[0].set(32, 1, blue);
  CHECK(d.composite(0, 32, 1) == red && d.composite(1, 32, 1) == blue &&
        !d.composite(2, 32, 1));
  d.frames[0].cells[1].set(32, 1, blue);
  d.layers[1].opacity = 128;
  CHECK(d.composite(0, 32, 1) == 0xff7f0080);
  d.layers[1].visible = false;
  CHECK(d.composite(0, 32, 1) == red);
  d.layers[1].visible = true;
  d.moveLayer(0, 1);
  CHECK(d.composite(0, 32, 1) == red && d.composite(1, 32, 1) == blue);
  d.removeLayer(1);
  CHECK(d.composite(0, 32, 1) == 0x800000ff && !d.composite(1, 32, 1));
  d.resize(33, 2);
  CHECK(d.composite(0, 32, 1) == 0x800000ff);
  d.resize(32, 2);
  d.resize(70, 42);
  CHECK(!d.composite(0, 32, 1) && !d.composite(2, 69, 41));
}

void history() {
  History h;
  CHECK(!h.go(false) && !h.go(true));
  h.checkpoint();
  h.current.cel().set(0, 0, red);
  auto first = h.current.revision;
  h.checkpoint();
  h.current.doc.addFrame(0, true);
  h.current.frame = 1;
  h.current.cel().set(0, 0, blue);
  auto second = h.current.revision;
  CHECK(h.go(false) && h.current.revision == first && h.current.frame == 0 &&
        h.current.cel().get(0, 0) == red);
  CHECK(h.go(true) && h.current.frame == 1 &&
        h.current.cel().get(0, 0) == blue);
  CHECK(h.go(false));
  h.checkpoint();
  CHECK(h.current.revision > second && !h.can(true));
}

QByteArray read(const QString &path) {
  QFile f(path);
  CHECK(f.open(QIODevice::ReadOnly));
  return f.readAll();
}

void compare(const Document &d, const Document &copy) {
  CHECK(copy.w == d.w && copy.h == d.h &&
        copy.frames.size() == d.frames.size() &&
        copy.layers.size() == d.layers.size());
  std::set<int> ids;
  for (size_t i = 0; i < d.layers.size(); ++i) {
    auto &a = d.layers[i], &b = copy.layers[i];
    CHECK(a.id == b.id && a.name == b.name && a.visible == b.visible &&
          a.opacity == b.opacity && a.locked == b.locked);
    CHECK(ids.insert(b.id).second);
  }
  for (size_t f = 0; f < d.frames.size(); ++f) {
    auto &a = d.frames[f], &b = copy.frames[f];
    CHECK(a.id == b.id && a.ms == b.ms && a.tag == b.tag &&
          b.cells.size() == copy.layers.size());
    CHECK(ids.insert(b.id).second);
    for (size_t l = 0; l < d.layers.size(); ++l)
      for (int y = 0; y < d.h; y++)
        for (int x = 0; x < d.w; x++)
          CHECK(a.cells[l].get(x, y) == b.cells[l].get(x, y));
  }
  CHECK(copy.next > *ids.rbegin());
}

void sheet(const Document &d, const QString &path, int cols) {
  exportSheet(d, path);
  auto info = QFileInfo(path);
  auto meta = QJsonDocument::fromJson(
                  read(info.dir().filePath(info.completeBaseName() + ".json")))
                  .object();
  CHECK(meta["version"].toInt() == 1 &&
        meta["image"].toString() == info.fileName());
  auto frames = meta["frames"].toArray();
  CHECK(frames.size() == int(d.frames.size()));
  QImage image(path);
  CHECK(image.size() ==
        QSize(cols * d.w, (frames.size() + cols - 1) / cols * d.h));
  for (int i = 0; i < frames.size(); i++) {
    auto frame = frames[i].toObject();
    int x = i % cols * d.w, y = i / cols * d.h;
    CHECK(frame["id"].toInt() == d.frames[i].id &&
          frame["index"].toInt(-1) == i);
    CHECK(frame["durationMs"].toInt() == d.frames[i].ms);
    CHECK(frame["tag"].toString().toStdString() == d.frames[i].tag);
    CHECK(frame["x"].toInt(-1) == x && frame["y"].toInt(-1) == y);
    CHECK(frame["w"].toInt() == d.w && frame["h"].toInt() == d.h);
    CHECK(image.copy(x, y, d.w, d.h).convertToFormat(QImage::Format_ARGB32) ==
          render(d, i));
  }
}

void shippedExamples() {
  QDir examples(QStringLiteral(SPRIXION_EXAMPLES_DIR));
  CHECK(examples.exists());
  QTemporaryDir out;
  CHECK(out.isValid());
  const auto roundTrip = [&](const Document &doc, const QString &name) {
    const auto path = out.filePath(name);
    save(doc, path);
    const auto saved = load(path);
    compare(doc, saved);
    CHECK(saved.next == doc.next);
  };
  const auto knight =
      load(examples.filePath(QStringLiteral("hero_knight.sprixion")));
  CHECK(knight.w == 64 && knight.h == 64 && knight.next == 17);
  CHECK(knight.layers.size() == 6u && knight.frames.size() == 10u);
  const int knightIds[] = {1, 3, 4, 5, 6, 7};
  const char *knightNames[] = {"BG Ref",    "Shadow",         "Cape",
                               "Hero Body", "Weapon (Sword)", "FX / Slash"};
  for (size_t i = 0; i < knight.layers.size(); ++i) {
    const auto &l = knight.layers[i];
    CHECK(l.id == knightIds[i] && l.name == knightNames[i] && !l.locked);
    CHECK(l.visible == (i != 0) && l.opacity == (i == 1 ? 128 : 255));
  }
  const int kFrames[] = {2, 8, 9, 10, 11, 12, 13, 14, 15, 16};
  const int kMs[] = {125, 125, 125, 100, 120, 70, 75, 125, 90, 135};
  const char *kTags[] = {"Idle",   "Idle",   "Idle",   "Idle", "Attack",
                         "Attack", "Attack", "Attack", "Hit",  "Hit"};
  for (size_t i = 0; i < knight.frames.size(); ++i) {
    const auto &f = knight.frames[i];
    CHECK(f.id == kFrames[i] && f.ms == kMs[i] && f.tag == kTags[i]);
    CHECK(f.cells.size() == knight.layers.size());
  }
  CHECK(knight.frames[0].cells[3].get(29, 12) == 0xFF201B39u);
  CHECK(knight.frames[0].cells[3].get(30, 12) == 0xFF201B39u);
  CHECK(knight.frames[1].cells[3].get(29, 13) == 0xFF201B39u);
  CHECK(knight.frames[1].cells[3].get(30, 13) == 0xFF201B39u);
  roundTrip(knight, QStringLiteral("hero_knight.sprixion"));
  const auto walk = load(examples.filePath(QStringLiteral("walk.sprixion")));
  CHECK(walk.w == 32 && walk.h == 32 && walk.next == 11);
  CHECK(walk.layers.size() == 2u && walk.frames.size() == 8u);
  const int walkIds[] = {1, 3};
  const char *walkNames[] = {"Adımlar", "Gövde"};
  for (size_t i = 0; i < walk.layers.size(); ++i) {
    const auto &l = walk.layers[i];
    CHECK(l.id == walkIds[i] && l.name == walkNames[i] && !l.locked);
    CHECK(l.visible && l.opacity == 255);
  }
  const int wFrames[] = {2, 4, 5, 6, 7, 8, 9, 10};
  for (size_t i = 0; i < walk.frames.size(); ++i) {
    const auto &f = walk.frames[i];
    CHECK(f.id == wFrames[i] && f.ms == (i % 2 == 0 ? 130 : 100));
    CHECK(f.tag.empty() && f.cells.size() == walk.layers.size());
  }
  CHECK(walk.frames[0].cells[1].get(13, 3) == 0xFF192039u);
  CHECK(walk.frames[0].cells[1].get(14, 3) == 0xFFFFB35Bu);
  CHECK(walk.frames[1].cells[1].get(13, 2) == 0xFF192039u);
  CHECK(walk.frames[1].cells[1].get(14, 2) == 0xFFFFB35Bu);
  roundTrip(walk, QStringLiteral("walk.sprixion"));
}

void files() {
  QTemporaryDir dir;
  CHECK(dir.isValid());
  CHECK(fits(32, 32, 512, 128) && !fits(33, 32, 512, 128));
  CHECK(!fits(0, 1, 1, 1) && !fits(limit + 1, 1, 1, 1) && !fits(1, 1, 0, 1) &&
        !fits(1, 1, 1, 0));
  auto path = dir.filePath("Yürüyüş.sprixion");
  auto png = dir.filePath("kare.png");
  auto d = walk();
  CHECK(d.frames.size() == 8 && d.layers.size() == 2 && d.w == 32 && d.h == 32);
  for (int i = 0; i < 8; i++) {
    CHECK(d.frames[i].ms == (i % 2 ? 100 : 130));
    auto img = render(d, i);
    CHECK(img.pixel(0, 0) == 0 && qAlpha(img.pixel(16, 12)) == 255);
    CHECK(img != render(d, (i + 1) % 8));
  }
  save(d, path);
  auto zip = read(path);
  CHECK(zip.startsWith("PK\x03\x04") && zip.contains("document.json") &&
        zip.contains("cells/"));
  auto copy = load(path);
  compare(d, copy);
  sheet(copy, dir.filePath("robot.walk.png"), 8);

  d.layers[0].visible = false;
  d.layers[0].locked = true;
  d.frames[1].tag = "Sekizli yürüyüş";
  d.layers[1].opacity = 128;
  d.frames[2].cells[1].set(0, 0, 0x80abcdef);
  save(d, path);
  compare(d, load(path));
  sheet(d, dir.filePath("tagged.png"), 8);
  auto img = render(d, 2);
  CHECK(img.pixel(0, 0) == 0x40abcdef);
  writePng(img, png);
  CHECK(render(importPng(png), 0) == img);
  auto oldPng = read(png);
  CHECK(QDir(dir.path()).mkdir("kare.json"));
  rejects([&] { exportSheet(d, png); });
  CHECK(QFileInfo(dir.filePath("kare.json")).isDir() && read(png) == oldPng);
  rejects([&] { load(png); });
  CHECK(QFile::resize(png, 32));
  rejects([&] { importPng(png); });
  rejects([&] { save(d, dir.filePath("missing/project.sprixion")); });
  QFile broken(path);
  CHECK(broken.open(QIODevice::WriteOnly));
  CHECK(broken.write(zip.left(32)) == 32);
  broken.close();
  rejects([&] { load(path); });

  Document wide(2048, 1);
  for (int i = 1; i < 5; i++)
    wide.addFrame(i - 1, false);
  wide.frames.back().cells[0].set(0, 0, red);
  sheet(wide, dir.filePath("wrapped.png"), 4);
}
void unchangedStrokes() {
  History h;
  Canvas c(h.current);
  c.resize(950, 370);
  c.show();
  c.fit();
  c.refresh();
  int edits = 0;
  c.begin = [&] { h.checkpoint(); };
  c.changed = [&] { ++edits; };
  auto q = [&](int x, int y) {
    return c.origin() + QPoint(x * c.zoom + 4, y * c.zoom + 4);
  };
  auto stroke = [&](Canvas::Tool t, std::initializer_list<QPoint> pts) {
    c.tool = t;
    auto i = pts.begin();
    QTest::mousePress(&c, Qt::LeftButton, Qt::NoModifier, q(i->x(), i->y()));
    for (++i; i != pts.end(); ++i)
      QTest::mouseMove(&c, q(i->x(), i->y()));
    QTest::mouseRelease(&c, Qt::LeftButton, Qt::NoModifier,
                        q((i - 1)->x(), (i - 1)->y()));
  };
  auto step = [&](bool r) {
    bool ok = h.go(r);
    c.refresh();
    return ok;
  };
  auto at = [&](int x, int y) { return h.current.cel().get(x, y); };
  stroke(Canvas::Pen, {{2, 2}});
  stroke(Canvas::Pen, {{6, 6}});
  CHECK(at(6, 6) == c.color && edits > 0);
  CHECK(step(false) && !at(6, 6));
  uint64_t saved = h.current.revision;
  edits = 0;
  auto noop = [&](Canvas::Tool t, int x, int y, int a, int b) {
    stroke(t, {{x, y}, {a, b}});
    CHECK(h.current.revision == saved && !edits);
  };
  noop(Canvas::Erase, 4, 4, 4, 4);
  noop(Canvas::Pen, 2, 2, 2, 2);
  noop(Canvas::Line, 2, 2, 2, 2);
  c.tolerance = 0;
  noop(Canvas::Bucket, 2, 2, 2, 2);
  c.dither = 1;
  noop(Canvas::Pen, 1, 0, 1, 0);
  c.dither = 0;
  c.tolerance = 10;
  for (bool k : {true, false}) {
    c.contiguous = k;
    noop(Canvas::Bucket, 2, 2, 2, 2);
  }
  c.tolerance = 0;
  c.contiguous = true;
  CHECK(step(true) && at(6, 6) == c.color);
  stroke(Canvas::Pen, {{2, 2}, {3, 2}, {4, 2}});
  CHECK(at(3, 2) == c.color && at(4, 2) == c.color);
  CHECK(step(false) && at(2, 2) == c.color && !at(3, 2) && !at(4, 2));
  stroke(Canvas::Pen, {{8, 8}});
  CHECK(at(8, 8) == c.color && !step(true));
  stroke(Canvas::Pen, {{10, 10}});
  stroke(Canvas::Pen, {{11, 11}});
  stroke(Canvas::Pen, {{14, 14}});
  CHECK(at(14, 14) == c.color);
  CHECK(step(false) && !at(14, 14));
  c.perfect = true;
  saved = h.current.revision;
  edits = 0;
  stroke(Canvas::Pen, {{10, 10}, {11, 10}, {11, 11}});
  CHECK(!at(11, 10) && at(10, 10) == c.color && at(11, 11) == c.color &&
        h.current.revision == saved && !edits);
  CHECK(step(true) && at(14, 14) == c.color);
  auto similarColor = c.color ^ 0x00000200u;
  h.current.cel().set(1, 8, c.color);
  h.current.cel().set(2, 8, c.color);
  h.current.cel().set(3, 8, similarColor);
  h.current.cel().set(1, 10, similarColor);
  c.refresh();
  c.tolerance = 10;
  c.contiguous = true;
  saved = h.current.revision;
  edits = 0;
  stroke(Canvas::Bucket, {{1, 8}});
  CHECK(at(3, 8) == c.color && at(1, 10) == similarColor &&
        h.current.revision != saved && edits > 0);
  CHECK(step(false) && at(3, 8) == similarColor && at(2, 8) == c.color &&
        at(1, 8) == c.color);
  c.tolerance = 0;
  c.changed = {};
  stroke(Canvas::Pen, {{12, 12}});
  CHECK(at(12, 12) == c.color);
}

void canvasTools() {
  State s;
  Canvas c(s);
  c.resize(950, 370);
  c.show();
  c.fit();
  c.refresh();
  auto q = [&](int x, int y) {
    return c.origin() + QPoint(x * c.zoom + 4, y * c.zoom + 4);
  };
  auto action = [&](Canvas::Tool t, int x, int y, int a, int b) {
    c.tool = t;
    QTest::mousePress(&c, Qt::LeftButton, Qt::NoModifier, q(x, y));
    QTest::mouseMove(&c, q(a, b));
    QTest::mouseRelease(&c, Qt::LeftButton, Qt::NoModifier, q(a, b));
  };
  CHECK(c.zoom == 9);
  action(Canvas::Rect, 10, 10, 7, 7);
  CHECK(s.cel().get(7, 7) == c.color && s.cel().get(8, 8) == 0);
  action(Canvas::Bucket, 8, 8, 8, 8);
  CHECK(s.cel().get(8, 8) == c.color && !s.cel().get(6, 8));
  c.filled = true;
  action(Canvas::Ellipse, 16, 16, 22, 22);
  CHECK(s.cel().get(19, 19) == c.color);
  action(Canvas::Select, 2, 2, 1, 1);
  CHECK(c.selection == QRect(1, 1, 2, 2));
  action(Canvas::Line, 1, 1, 4, 4);
  CHECK(s.cel().get(2, 2) == c.color && !s.cel().get(3, 3));
  c.selection = {};
  c.mirrorX = true;
  action(Canvas::Pen, 4, 10, 4, 10);
  CHECK(s.cel().get(27, 10) == c.color);
  s.doc.layers[0].locked = true;
  action(Canvas::Erase, 4, 10, 4, 10);
  CHECK(s.cel().get(4, 10) == c.color);
}

void mirroredShapePreview() {
  constexpr Pixel halfRed = 0x80ff0000u;
  auto singleBlend = [&](QRgb bg) {
    QImage dst(1, 1, QImage::Format_ARGB32);
    dst.setPixel(0, 0, bg);
    QImage src(1, 1, QImage::Format_ARGB32);
    src.setPixel(0, 0, halfRed);
    QPainter p(&dst);
    p.drawImage(0, 0, src);
    return dst.pixel(0, 0);
  };
  auto renderWidget = [](Canvas &c) {
    QImage out(c.size(), QImage::Format_ARGB32);
    c.render(&out);
    return out;
  };
  auto capture = [&](Canvas &c, int w, int h) {
    const QImage frame = renderWidget(c);
    std::vector<QRgb> px(static_cast<size_t>(w) * static_cast<size_t>(h));
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x) {
        const QPoint pt = c.origin() + QPoint(x * c.zoom + c.zoom / 2,
                                              y * c.zoom + c.zoom / 2);
        px[static_cast<size_t>(y) * static_cast<size_t>(w) +
           static_cast<size_t>(x)] = frame.pixel(pt);
      }
    return px;
  };
  struct Case {
    int w, h;
    QPoint start, end;
    QRect selection;
    bool mirrorX, mirrorY;
    bool expectReflectedOnly;
  };
  auto runCase = [&](Canvas::Tool tool, bool filled, const Case &tc) {
    History h;
    h.current.doc = Document(tc.w, tc.h);
    Canvas c(h.current);
    c.resize(360, 320);
    c.show();
    c.zoom = 12;
    c.grid = false;
    c.onion = false;
    c.tileGrid = false;
    c.mirrorX = tc.mirrorX;
    c.mirrorY = tc.mirrorY;
    c.selection = tc.selection;
    c.tool = tool;
    c.filled = filled;
    c.brushSize = 1;
    c.color = halfRed;
    c.begin = [&] { h.checkpoint(); };
    c.changed = [&] { c.refresh(); };
    c.refresh();
    auto cellCenter = [&](QPoint pt) {
      return c.origin() +
             QPoint(pt.x() * c.zoom + c.zoom / 2, pt.y() * c.zoom + c.zoom / 2);
    };
    const auto beforePx = capture(c, tc.w, tc.h);
    QTest::mousePress(&c, Qt::LeftButton, Qt::NoModifier, cellCenter(tc.start));
    QTest::mouseMove(&c, cellCenter(tc.end));
    const auto previewPx = capture(c, tc.w, tc.h);
    QTest::mouseRelease(&c, Qt::LeftButton, Qt::NoModifier, cellCenter(tc.end));

    // Also measure unmirrored coverage for the reflected-only hit assertion.
    int reflectedOnlyHits = 0;
    std::vector<Pixel> committed(static_cast<size_t>(tc.w) *
                                 static_cast<size_t>(tc.h));
    if (tc.expectReflectedOnly) {
      History plain;
      plain.current.doc = Document(tc.w, tc.h);
      Canvas pc(plain.current);
      pc.resize(360, 320);
      pc.show();
      pc.zoom = 12;
      pc.grid = false;
      pc.onion = false;
      pc.tool = tool;
      pc.filled = filled;
      pc.brushSize = 1;
      pc.color = halfRed;
      pc.selection = tc.selection;
      pc.refresh();
      auto pCenter = [&](QPoint pt) {
        return pc.origin() + QPoint(pt.x() * pc.zoom + pc.zoom / 2,
                                    pt.y() * pc.zoom + pc.zoom / 2);
      };
      QTest::mousePress(&pc, Qt::LeftButton, Qt::NoModifier, pCenter(tc.start));
      QTest::mouseMove(&pc, pCenter(tc.end));
      QTest::mouseRelease(&pc, Qt::LeftButton, Qt::NoModifier, pCenter(tc.end));
      for (int y = 0; y < tc.h; ++y)
        for (int x = 0; x < tc.w; ++x)
          if (h.current.cel().get(x, y) && !plain.current.cel().get(x, y))
            ++reflectedOnlyHits;
      CHECK(reflectedOnlyHits > 0);
    }

    int changed = 0;
    for (int y = 0; y < tc.h; ++y) {
      for (int x = 0; x < tc.w; ++x) {
        const size_t idx = static_cast<size_t>(y) * static_cast<size_t>(tc.w) +
                           static_cast<size_t>(x);
        const Pixel px = h.current.cel().get(x, y);
        committed[idx] = px;
        const bool previewCovered = previewPx[idx] != beforePx[idx];
        CHECK(previewCovered == (px != 0));
        if (!tc.selection.isEmpty() && !tc.selection.contains(x, y))
          CHECK(!px && !previewCovered);
        if (px) {
          ++changed;
          CHECK(px == halfRed);
          if (tc.mirrorX || tc.mirrorY || !filled)
            CHECK(previewPx[idx] == singleBlend(beforePx[idx]));
        }
      }
    }
    CHECK(changed > 0);
    CHECK(h.go(false));
    c.refresh();
    for (int y = 0; y < tc.h; ++y)
      for (int x = 0; x < tc.w; ++x)
        CHECK(h.current.cel().get(x, y) == 0);
    CHECK(h.go(true));
    c.refresh();
    for (int y = 0; y < tc.h; ++y)
      for (int x = 0; x < tc.w; ++x)
        CHECK(h.current.cel().get(x, y) ==
              committed[static_cast<size_t>(y) * static_cast<size_t>(tc.w) +
                        static_cast<size_t>(x)]);
  };

  for (auto tool : {Canvas::Line, Canvas::Rect, Canvas::Ellipse}) {
    for (bool filled : {false, true}) {
      if (tool == Canvas::Line && filled)
        continue;
      for (bool mx : {false, true}) {
        for (bool my : {false, true}) {
          // Odd canvas (11x9, center 5,4): drag crossing center so reflected
          // points overlap on center and across both axes.
          runCase(tool, filled, {11, 9, {2, 2}, {8, 6}, {}, mx, my, false});
          // Even canvas (10x12, seam 4|5, 5|6): drag crossing center seam.
          runCase(tool, filled, {10, 12, {2, 3}, {7, 8}, {}, mx, my, false});
          // Asymmetric selection with reflected-only hits when mirroring.
          if (mx && !my)
            runCase(
                tool, filled,
                {11, 9, {3, 1}, {9, 7}, QRect(0, 0, 5, 9), true, false, true});
          else if (!mx && my)
            runCase(tool, filled,
                    {10,
                     12,
                     {1, 3},
                     {8, 10},
                     QRect(0, 0, 10, 6),
                     false,
                     true,
                     true});
          else if (mx && my)
            runCase(
                tool, filled,
                {10, 12, {2, 2}, {9, 11}, QRect(0, 0, 5, 6), true, true, true});
          else
            runCase(tool, filled,
                    {10,
                     12,
                     {2, 2},
                     {9, 11},
                     QRect(0, 0, 5, 6),
                     false,
                     false,
                     false});
        }
      }
      // Odd single-point center hit with both mirrors enabled.
      runCase(tool, filled, {11, 9, {5, 4}, {5, 4}, {}, true, true, false});
    }
  }

  // Sparse distant mirrors on a larger canvas (all 4 corners visible).
  {
    constexpr int w = 128, h = 128;
    History hist;
    hist.current.doc = Document(w, h);
    Canvas c(hist.current);
    c.resize(320, 320);
    c.show();
    c.zoom = 2;
    c.grid = false;
    c.onion = false;
    c.tileGrid = false;
    c.mirrorX = true;
    c.mirrorY = true;
    c.tool = Canvas::Rect;
    c.filled = false;
    c.brushSize = 1;
    c.color = halfRed;
    c.begin = [&] { hist.checkpoint(); };
    c.changed = [&] { c.refresh(); };
    c.refresh();
    auto cellCenter = [&](QPoint pt) {
      return c.origin() +
             QPoint(pt.x() * c.zoom + c.zoom / 2, pt.y() * c.zoom + c.zoom / 2);
    };
    const auto beforePx = capture(c, w, h);
    QTest::mousePress(&c, Qt::LeftButton, Qt::NoModifier, cellCenter({2, 3}));
    QTest::mouseMove(&c, cellCenter({6, 7}));
    const auto previewPx = capture(c, w, h);
    QTest::mouseRelease(&c, Qt::LeftButton, Qt::NoModifier, cellCenter({6, 7}));
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x) {
        const size_t idx = static_cast<size_t>(y) * static_cast<size_t>(w) +
                           static_cast<size_t>(x);
        const Pixel px = hist.current.cel().get(x, y);
        CHECK((previewPx[idx] != beforePx[idx]) == (px != 0));
        if (px)
          CHECK(previewPx[idx] == singleBlend(beforePx[idx]));
      }
    CHECK(hist.go(false));
    c.refresh();
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x)
        CHECK(hist.current.cel().get(x, y) == 0);
  }
}

void editor() {
  Editor e;
  e.resize(1508, 824);
  e.show();
  e.activateWindow();
  QApplication::processEvents();
  auto *canvas = dynamic_cast<Canvas *>(e.findChild<QWidget *>("canvas"));
  auto *frames = dynamic_cast<Timeline *>(e.findChild<QWidget *>("frames"));
  CHECK(canvas && frames && frames->count() == 1);
  auto button = [&](QString key) {
    for (auto *b : e.findChildren<QPushButton *>())
      if (b->shortcut() == QKeySequence(key)) {
        QTest::mouseClick(b, Qt::LeftButton);
        return;
      }
    throw std::runtime_error("Missing button " + key.toStdString());
  };
  auto pos = [&](int x, int y) {
    int z = canvas->zoom;
    return canvas->origin() + QPoint(x * z + z / 2, y * z + z / 2);
  };
  auto pick = [&](int x, int y) {
    QTest::mouseClick(canvas, Qt::RightButton, Qt::NoModifier, pos(x, y));
    return canvas->color;
  };
  auto ink = canvas->color;
  auto cleanTitle = e.windowTitle();
  QTest::mousePress(canvas, Qt::LeftButton, Qt::NoModifier, pos(4, 8));
  QTest::mouseMove(canvas, pos(9, 8));
  QTest::mouseRelease(canvas, Qt::LeftButton, Qt::NoModifier, pos(13, 8));
  CHECK(e.windowTitle() != cleanTitle);
  for (int x = 4; x <= 13; ++x)
    CHECK(pick(x, 8) == ink);
  CHECK(!pick(9, 9));
  QTest::keySequence(canvas, QKeySequence("Ctrl+Z"));
  CHECK(e.windowTitle() == cleanTitle && !pick(4, 8) && !pick(13, 8));
  QTest::keySequence(canvas, QKeySequence("Ctrl+Shift+Z"));
  CHECK(pick(9, 8) == ink);
  button("Ctrl+D");
  CHECK(frames->count() == 2 && frames->currentRow() == 1 && pick(9, 8) == ink);
  CHECK(!canvas->prev.isNull() && canvas->next.isNull());
  QSpinBox *duration = nullptr;
  for (auto *spin : e.findChildren<QSpinBox *>())
    if (spin->suffix().trimmed() == "ms")
      duration = spin;
  CHECK(duration && duration->value() == 120);
  duration->setValue(250);
  frames->setCurrentRow(0);
  CHECK(duration->value() == 120);
  frames->setCurrentRow(1);
  CHECK(duration->value() == 250);
  button("E");
  QTest::mouseClick(canvas, Qt::LeftButton, Qt::NoModifier, pos(9, 8));
  CHECK(!pick(9, 8));
  frames->setCurrentRow(0);
  CHECK(pick(9, 8) == ink && canvas->prev.isNull() && !canvas->next.isNull());
  CHECK(duration->value() == 120);
  button("Alt+N");
  CHECK(frames->count() == 3 && frames->currentRow() == 1 && !pick(8, 8));
  QTest::keySequence(canvas, QKeySequence("Ctrl+Z"));
  CHECK(frames->count() == 2 && frames->currentRow() == 0);
  button("B");
  CHECK(pick(8, 8) == ink);
  e.reset(walk(), "Robot.sprixion");
  QApplication::processEvents();
  QTest::keySequence(canvas, QKeySequence("Ctrl+Z"));
  CHECK(frames->count() == 8 && frames->currentRow() == 0);
  CHECK(duration->value() == 130);
  button("Space");
  CHECK(canvas->playing && canvas->prev.isNull() && canvas->next.isNull());
  CHECK(QTest::qWaitFor([&] { return frames->currentRow() != 0; }, 2000));
  button("Space");
  CHECK(!canvas->playing);
  const int robotFrame = frames->currentRow();
  e.example();
  QApplication::processEvents();
  auto language = [&](bool tr) {
    const auto key = tr ? "langTR" : "langEN";
    auto *item = e.findChild<QAction *>(key);
    CHECK(item);
    item->trigger();
    QApplication::processEvents();
    CHECK(turkish() == tr);
    auto *current = e.findChild<QAction *>(key);
    CHECK(current && current->isChecked());
    CHECK(e.menuBar()->actions().front()->text().remove('&') ==
          (tr ? "Dosya" : "File"));
    // Menus and timeline are reconstructed on a language change.
    frames = dynamic_cast<Timeline *>(e.findChild<QWidget *>("frames"));
    canvas = dynamic_cast<Canvas *>(e.findChild<QWidget *>("canvas"));
    CHECK(canvas && frames && frames->count() == 10 &&
          frames->currentRow() == 3);
  };
  language(true);
  if (auto trPath = qEnvironmentVariable("SPRIX_TR_SCREENSHOT");
      !trPath.isEmpty()) {
    e.resize(1508, 824);
    QApplication::processEvents();
    canvas->fit();
    QApplication::processEvents();
    CHECK(e.grab().save(trPath));
  }
  language(false);
  auto *bar = e.findChild<QTabBar *>("documents");
  CHECK(bar && bar->count() == 2 &&
        bar->tabText(bar->currentIndex()).contains("hero_knight"));
  auto path = qEnvironmentVariable("SPRIX_SCREENSHOT");
  if (!path.isEmpty()) {
    e.resize(1508, 824);
    QApplication::processEvents();
    canvas->fit();
    QApplication::processEvents();
    CHECK(e.grab().save(path));
  }
  CHECK(QTest::qWaitFor([&] { return canvas->isVisible() && bar->isVisible(); }, 1000));
  QTest::keySequence(canvas, QKeySequence("Ctrl+W"));
  QApplication::processEvents();
  CHECK(bar->count() == 1 && bar->tabText(0).contains("Robot"));
  CHECK(frames->count() == 8 && frames->currentRow() == robotFrame);
}
} // namespace

namespace spr {
struct PlaybackTest {
  static void run() {
    Document doc(4, 4);
    doc.frames[0].ms = 40;
    doc.addFrame(0, false);
    doc.frames[1].ms = 100;
    doc.addFrame(1, false);
    doc.frames[2].ms = 60;

    qint64 now = 1000, renderEnd = 1000;
    bool startRead = false;
    Editor e;
    e.reset(doc, QStringLiteral("Playback.sprixion"));
    e.playbackNow = [&] {
      if (startRead) {
        startRead = false;
        return now;
      }
      return renderEnd;
    };
    auto start = [&](int renderMs) {
      startRead = true;
      renderEnd = now + renderMs;
      e.togglePlay();
      now = renderEnd;
    };
    auto fire = [&](int renderMs) {
      CHECK(e.canvas->playing && e.timer.isActive());
      renderEnd = now + renderMs;
      e.timer.stop();
      CHECK(
          QMetaObject::invokeMethod(&e.timer, "timeout", Qt::DirectConnection));
      now = renderEnd;
    };

    // Mixed durations (40/100/60 ms) with 10 ms render across 2 loops.
    const qint64 t0 = now;
    e.loop = true;
    std::vector<int> intervals;
    const std::vector<int> expected = {30, 90, 50, 30, 90, 50};
    for (int k = 0; k < 6; ++k) {
      if (k == 0)
        start(10);
      else
        fire(10);
      CHECK(e.canvas->playing && e.s.frame == k % 3);
      intervals.push_back(e.timer.interval());
      now += e.timer.interval();
    }
    e.stop();
    CHECK(!e.canvas->playing && !e.timer.isActive());
    const qint64 elapsed = now - t0;
    const qint64 drift = elapsed - 400;
    std::cout << "playback drift: " << drift << " ms (elapsed " << elapsed
              << " ms, expected 400 ms)\n";
    CHECK(e.timer.timerType() == Qt::PreciseTimer);
    CHECK(drift == 0);
    CHECK(intervals == expected);

    // Non-loop stops after playing the last frame.
    e.loop = false;
    e.s.frame = 0;
    now = 2000;
    start(10);
    CHECK(e.canvas->playing && e.s.frame == 0 && e.timer.interval() == 30);
    now += e.timer.interval();
    fire(10);
    CHECK(e.canvas->playing && e.s.frame == 1 && e.timer.interval() == 90);
    now += e.timer.interval();
    fire(10);
    CHECK(e.canvas->playing && e.s.frame == 2 && e.timer.interval() == 50);
    now += e.timer.interval();
    fire(10);
    CHECK(!e.canvas->playing && !e.timer.isActive() && e.s.frame == 2);

    // Stop/restart anchors a fresh epoch.
    e.loop = true;
    e.s.frame = 0;
    now = 3000;
    start(0);
    CHECK(e.canvas->playing && e.timer.interval() == 40);
    e.togglePlay();
    CHECK(!e.canvas->playing && !e.timer.isActive());
    now = 9000;
    start(10);
    CHECK(e.canvas->playing && e.s.frame == 0 && e.timer.interval() == 30);
    e.stop();

    // Late callback compensation and incidental refresh preserves deadline.
    e.s.frame = 0;
    now = 4000;
    start(0);
    CHECK(e.canvas->playing && e.timer.interval() == 40);
    now = 4055; // 15 ms late + 5 ms render -> 80 ms left until 4140
    fire(5);
    CHECK(e.canvas->playing && e.s.frame == 1 && e.timer.interval() == 80);
    now = 4090;
    renderEnd = now;
    e.refresh();
    CHECK(e.timer.isActive() && e.timer.interval() == 80);
    now = 4150; // 10 ms past preserved 4140 deadline -> 50 ms left until 4200
    fire(0);
    CHECK(e.canvas->playing && e.s.frame == 2 && e.timer.interval() == 50);
    e.stop();

    // Severe overrun (>= one full duration) rebases deadline to now + duration.
    e.s.frame = 0;
    now = 5000;
    start(0);
    CHECK(e.canvas->playing && e.timer.interval() == 40);
    now = 5240; // frame 1 deadline 5140 overrun by 100 ms (full duration)
    fire(0);
    CHECK(e.canvas->playing && e.s.frame == 1 && e.timer.interval() == 100);
    now += e.timer.interval();
    fire(0);
    CHECK(e.canvas->playing && e.s.frame == 2 && e.timer.interval() == 60);
    e.stop();
    CHECK(!e.canvas->playing && !e.timer.isActive());
  }
};

struct LockedLayerTest {
  static void compareDocs(const Document &a, const Document &b) {
    compare(a, b);
    CHECK(a.next == b.next);
  }
  static QAction *menuAction(Editor &e, const QString &menuTitle,
                             const QString &actionText) {
    for (auto *m : e.menuBar()->findChildren<QMenu *>(
             QString(), Qt::FindDirectChildrenOnly)) {
      if (m->title().remove('&') == menuTitle) {
        for (auto *a : m->actions())
          if (a->text() == actionText)
            return a;
      }
    }
    throw std::runtime_error("Missing menu action " + menuTitle.toStdString() +
                             " -> " + actionText.toStdString());
  }
  static QPushButton *toolButton(Editor &e, const QString &name) {
    for (auto *b : e.findChildren<QPushButton *>())
      if (b->accessibleName() == name)
        return b;
    throw std::runtime_error("Missing button " + name.toStdString());
  }
  static void run() {
    Editor e;
    e.resize(1508, 824);
    e.show();
    e.activateWindow();
    QApplication::processEvents();

    // Build a 2-layer document with distinct asymmetric pixels so flips and
    // rotations visibly change the active layer.
    Document doc(8, 8);
    doc.layers[0].name = "Base";
    doc.frames[0].cells[0].set(0, 0, red);
    doc.addLayer();
    doc.layers[1].name = "Top";
    doc.frames[0].cells[1].set(1, 2, blue);
    e.reset(doc, QStringLiteral("Locked.sprixion"));
    e.s.layer = 1;
    e.refresh();
    QApplication::processEvents();

    // Lock the active layer via the timeline toggle first, then seed both undo
    // and redo availability while locked so blocked actions must preserve both
    // stacks, the revision, and the clean/dirty flag.
    e.frames->toggleLock(1);
    CHECK(e.d.layers[1].locked);
    e.change([&] { e.s.cel().set(2, 2, 0xff00ff00u); });
    e.change([&] { e.s.cel().set(3, 2, 0xffffff00u); });
    CHECK(e.history.go(false));
    e.refresh();
    CHECK(e.d.layers[1].locked);
    e.saved = e.s.revision;
    e.updateTitle();
    e.canvas->selection = QRect(1, 2, 2, 1);
    e.canvas->update();
    const QString cleanTitle = e.windowTitle();

    auto assertUnchanged = [&](const Document &expectedDoc,
                               uint64_t expectedRev, int expectedLayer,
                               int expectedFrame, bool expectedUndo,
                               bool expectedRedo) {
      compareDocs(expectedDoc, e.d);
      CHECK(e.s.revision == expectedRev);
      CHECK(e.saved == expectedRev);
      CHECK(e.s.layer == expectedLayer);
      CHECK(e.s.frame == expectedFrame);
      CHECK(e.history.can(false) == expectedUndo);
      CHECK(e.history.can(true) == expectedRedo);
      CHECK(e.windowTitle() == cleanTitle);
    };
    auto assertLockedFeedback = [&] {
      CHECK(e.status->text() == tr2("Locked layer", "Katman kilitli"));
    };
    auto clearStatus = [&] { e.status->setText(QStringLiteral("ready")); };

    const Document snapshot = e.d;
    const uint64_t rev = e.s.revision;
    const bool hadUndo = e.history.can(false);
    const bool hadRedo = e.history.can(true);
    CHECK(e.d.layers[1].locked && hadUndo && hadRedo);

    // 1. Delete layer via Layer menu and timeline toolbar button.
    auto *menuDelete = menuAction(e, "Layer", "Delete layer");
    auto *barDelete = toolButton(e, "Delete layer");
    CHECK(menuDelete->isEnabled() && barDelete->isEnabled());
    clearStatus();
    menuDelete->trigger();
    assertLockedFeedback();
    assertUnchanged(snapshot, rev, 1, 0, hadUndo, hadRedo);

    clearStatus();
    QTest::mouseClick(barDelete, Qt::LeftButton);
    assertLockedFeedback();
    assertUnchanged(snapshot, rev, 1, 0, hadUndo, hadRedo);

    // 2. Transforms via Sprite menu and tool rail buttons.
    auto *menuFlip = menuAction(e, "Sprite", "Flip active cel horizontally");
    auto *menuRotate = menuAction(e, "Sprite", "Rotate active cel 180°");
    auto *railFlip = toolButton(e, "Flip active cel horizontally");
    auto *railRotate = toolButton(e, "Rotate active cel 180°");
    CHECK(menuFlip->isEnabled() && menuRotate->isEnabled() &&
          railFlip->isEnabled() && railRotate->isEnabled());
    const std::function<void()> transforms[] = {
        [&] { menuFlip->trigger(); }, [&] { menuRotate->trigger(); },
        [&] { QTest::mouseClick(railFlip, Qt::LeftButton); },
        [&] { QTest::mouseClick(railRotate, Qt::LeftButton); }};
    for (const auto &trigger : transforms) {
      clearStatus();
      trigger();
      assertLockedFeedback();
      assertUnchanged(snapshot, rev, 1, 0, hadUndo, hadRedo);
    }

    // 3. Clear selection via Select menu.
    auto *menuClear = menuAction(e, "Select", "Clear selection");
    CHECK(menuClear->isEnabled());
    clearStatus();
    menuClear->trigger();
    assertLockedFeedback();
    assertUnchanged(snapshot, rev, 1, 0, hadUndo, hadRedo);

    // 4. Drawing tools on canvas when locked.
    auto pixelPos = [&](int x, int y) {
      return e.canvas->origin() +
             QPoint(x * e.canvas->zoom + e.canvas->zoom / 2,
                    y * e.canvas->zoom + e.canvas->zoom / 2);
    };
    e.canvas->selection = {};
    e.canvas->fit();
    QApplication::processEvents();
    for (auto tool : {Canvas::Pen, Canvas::Erase, Canvas::Bucket, Canvas::Line,
                      Canvas::Rect, Canvas::Ellipse}) {
      e.canvas->tool = tool;
      clearStatus();
      QTest::mousePress(e.canvas, Qt::LeftButton, Qt::NoModifier,
                        pixelPos(1, 2));
      QTest::mouseMove(e.canvas, pixelPos(4, 5));
      QTest::mouseRelease(e.canvas, Qt::LeftButton, Qt::NoModifier,
                          pixelPos(4, 5));
      assertLockedFeedback();
      assertUnchanged(snapshot, rev, 1, 0, hadUndo, hadRedo);
    }

    // Verify Turkish status feedback as well.
    e.canvas->selection = QRect(1, 2, 1, 1);
    auto *trLang = e.findChild<QAction *>("langTR");
    CHECK(trLang);
    trLang->trigger();
    QApplication::processEvents();
    clearStatus();
    menuAction(e, "Katman", "Katmanı sil")->trigger();
    assertLockedFeedback();
    assertUnchanged(snapshot, rev, 1, 0, hadUndo, hadRedo);
    auto *enLang = e.findChild<QAction *>("langEN");
    CHECK(enLang);
    enLang->trigger();
    QApplication::processEvents();

    // 5. Unlocking restores transforms, selection clear, drawing, and delete
    // with proper undo/redo.
    e.frames->toggleLock(1);
    CHECK(!e.d.layers[1].locked);

    // Flip via menu + undo.
    menuAction(e, "Sprite", "Flip active cel horizontally")->trigger();
    CHECK(e.s.cel().get(6, 2) == blue && e.s.cel().get(1, 2) == 0);
    CHECK(e.history.go(false));
    e.refresh();
    CHECK(e.s.cel().get(1, 2) == blue && e.s.cel().get(6, 2) == 0);

    // Rotate via rail + undo.
    QTest::mouseClick(toolButton(e, "Rotate active cel 180°"), Qt::LeftButton);
    CHECK(e.s.cel().get(6, 5) == blue && e.s.cel().get(1, 2) == 0);
    CHECK(e.history.go(false));
    e.refresh();
    CHECK(e.s.cel().get(1, 2) == blue);

    // Clear selection via menu + undo.
    e.canvas->selection = QRect(1, 2, 1, 1);
    menuAction(e, "Select", "Clear selection")->trigger();
    CHECK(e.s.cel().get(1, 2) == 0);
    CHECK(e.history.go(false));
    e.refresh();
    CHECK(e.s.cel().get(1, 2) == blue);

    // Draw via canvas + undo.
    e.canvas->selection = {};
    e.canvas->tool = Canvas::Pen;
    e.canvas->color = red;
    e.canvas->fit();
    QApplication::processEvents();
    QTest::mouseClick(e.canvas, Qt::LeftButton, Qt::NoModifier, pixelPos(5, 5));
    CHECK(e.s.cel().get(5, 5) == red);
    CHECK(e.history.go(false));
    e.refresh();
    CHECK(e.s.cel().get(5, 5) == 0);

    // Delete via menu + undo.
    menuAction(e, "Layer", "Delete layer")->trigger();
    CHECK(e.d.layers.size() == 1 && e.s.layer == 0);
    CHECK(e.history.go(false));
    e.refresh();
    CHECK(e.d.layers.size() == 2 && e.s.layer == 1);

    // Delete via timeline toolbar button (leaves one layer for last-layer
    // checks).
    QTest::mouseClick(toolButton(e, "Delete layer"), Qt::LeftButton);
    CHECK(e.d.layers.size() == 1 && e.s.layer == 0);

    // 6. Last-layer rule: deleting the only layer is blocked whether unlocked
    // or locked (locked reports locked feedback).
    const Document singleDoc = e.d;
    const uint64_t singleRev = e.s.revision;
    e.saved = singleRev;
    e.updateTitle();
    const QString singleTitle = e.windowTitle();
    const bool singleUndo = e.history.can(false);
    const bool singleRedo = e.history.can(true);
    menuAction(e, "Layer", "Delete layer")->trigger();
    compareDocs(singleDoc, e.d);
    CHECK(e.s.revision == singleRev && e.saved == singleRev &&
          e.windowTitle() == singleTitle &&
          e.history.can(false) == singleUndo &&
          e.history.can(true) == singleRedo);

    e.frames->toggleLock(0);
    CHECK(e.d.layers[0].locked);
    const Document lockedSingleDoc = e.d;
    const uint64_t lockedSingleRev = e.s.revision;
    e.saved = lockedSingleRev;
    e.updateTitle();
    const QString lockedSingleTitle = e.windowTitle();
    clearStatus();
    menuAction(e, "Layer", "Delete layer")->trigger();
    assertLockedFeedback();
    compareDocs(lockedSingleDoc, e.d);
    CHECK(e.s.revision == lockedSingleRev && e.saved == lockedSingleRev &&
          e.windowTitle() == lockedSingleTitle && e.history.can(false) &&
          !e.history.can(true));

    // Unlocking restores the unlocked state, and undo re-locks it cleanly.
    e.frames->toggleLock(0);
    CHECK(!e.d.layers[0].locked);
    CHECK(e.history.go(false));
    e.refresh();
    CHECK(e.d.layers[0].locked);
  }
  static void celTransforms() {
    Editor e;
    e.resize(1508, 824);
    e.show();
    e.activateWindow();
    QApplication::processEvents();

    auto checkLabels = [&](const QString &flip, const QString &rotate) {
      auto *menuFlip = menuAction(e, "Sprite", flip);
      auto *menuRotate = menuAction(e, "Sprite", rotate);
      auto *railFlip = toolButton(e, flip);
      auto *railRotate = toolButton(e, rotate);
      CHECK(menuFlip->text() == flip && railFlip->accessibleName() == flip &&
            railFlip->toolTip() == flip);
      CHECK(menuRotate->text() == rotate &&
            railRotate->accessibleName() == rotate &&
            railRotate->toolTip() == rotate);
    };

    CHECK(!turkish());
    checkLabels(QStringLiteral("Flip active cel horizontally"),
                QStringLiteral("Rotate active cel 180°"));
    auto *trLang = e.findChild<QAction *>("langTR");
    CHECK(trLang);
    trLang->trigger();
    QApplication::processEvents();
    CHECK(turkish());
    checkLabels(QStringLiteral("Etkin hücreyi yatay çevir"),
                QStringLiteral("Etkin hücreyi 180° döndür"));
    auto *enLang = e.findChild<QAction *>("langEN");
    CHECK(enLang);
    enLang->trigger();
    QApplication::processEvents();
    CHECK(!turkish());

    // Asymmetric 2-layer, 2-frame doc: transforms affect only the active cel.
    Document doc(8, 8);
    doc.layers[0].name = "Base";
    doc.frames[0].cells[0].set(0, 1, red);
    doc.addLayer();
    doc.layers[1].name = "Top";
    doc.frames[0].cells[1].set(1, 2, blue);
    doc.addFrame(0, false);
    doc.frames[1].cells[0].set(2, 3, 0xff00ff00u);
    doc.frames[1].cells[1].set(3, 1, 0xffffff00u);
    e.reset(doc, QStringLiteral("CelTransform.sprixion"));
    e.s.layer = 1;
    e.s.frame = 0;
    e.refresh();
    QApplication::processEvents();

    const Document before = e.d;
    auto checkOtherCelsUnchanged = [&] {
      for (size_t f = 0; f < before.frames.size(); ++f) {
        for (size_t l = 0; l < before.layers.size(); ++l) {
          if (f == 0 && l == 1)
            continue;
          for (int y = 0; y < before.h; ++y)
            for (int x = 0; x < before.w; ++x)
              CHECK(e.d.frames[f].cells[l].get(x, y) ==
                    before.frames[f].cells[l].get(x, y));
        }
      }
    };

    const QString flipLabel = QStringLiteral("Flip active cel horizontally");
    const QString rotateLabel = QStringLiteral("Rotate active cel 180°");
    auto *menuFlip = menuAction(e, "Sprite", flipLabel);
    auto *menuRotate = menuAction(e, "Sprite", rotateLabel);
    auto *railFlip = toolButton(e, flipLabel);
    auto *railRotate = toolButton(e, rotateLabel);

    const struct {
      std::function<void()> trigger;
      int dstX;
      int dstY;
    } cases[] = {
        {[&] { menuFlip->trigger(); }, 6, 2},
        {[&] { QTest::mouseClick(railFlip, Qt::LeftButton); }, 6, 2},
        {[&] { menuRotate->trigger(); }, 6, 5},
        {[&] { QTest::mouseClick(railRotate, Qt::LeftButton); }, 6, 5},
    };
    for (const auto &c : cases) {
      c.trigger();
      for (int y = 0; y < before.h; ++y)
        for (int x = 0; x < before.w; ++x)
          CHECK(e.s.cel().get(x, y) == (x == c.dstX && y == c.dstY ? blue : 0));
      checkOtherCelsUnchanged();
      CHECK(e.history.go(false));
      e.refresh();
      compareDocs(before, e.d);
      CHECK(!e.history.can(false));
    }
  }
};

struct TabViewStateTest {
  static QPoint canvasPan(const Canvas &c, const Document &d) {
    return c.origin() - QPoint((c.width() - d.w * c.zoom) / 2,
                               (c.height() - d.h * c.zoom) / 2);
  }
  static void dragPan(Canvas *c, QPoint delta) {
    const QPoint start = c->rect().center();
    QTest::mousePress(c, Qt::MiddleButton, Qt::NoModifier, start);
    QTest::mouseMove(c, start + delta);
    QTest::mouseRelease(c, Qt::MiddleButton, Qt::NoModifier, start + delta);
  }
  static QAction *menuAction(Editor &e, const QString &menuTitle,
                             const QString &actionText) {
    for (auto *m : e.menuBar()->findChildren<QMenu *>(
             QString(), Qt::FindDirectChildrenOnly)) {
      if (m->title().remove('&') == menuTitle) {
        for (auto *a : m->actions())
          if (a->text() == actionText)
            return a;
      }
    }
    throw std::runtime_error("Missing menu action " + menuTitle.toStdString() +
                             " -> " + actionText.toStdString());
  }
  static void run() {
    QTemporaryDir dir;
    CHECK(dir.isValid());
    Editor e;
    e.resize(1508, 824);
    e.show();
    e.activateWindow();
    QApplication::processEvents();

    auto *canvas = e.canvas;
    auto checkLabels = [&](const QRect &expectedSel) {
      CHECK(e.zoomLabel->text() == QString("%1%").arg(canvas->zoom * 100));
      CHECK(e.dimensions->text() == QString("%1×%2").arg(e.d.w).arg(e.d.h));
      if (expectedSel.isEmpty())
        CHECK(!e.status->text().startsWith(tr2("Selection", "Seçim")));
      else
        CHECK(e.status->text() ==
              tr2("Selection", "Seçim") + QString("  %1 × %2")
                                              .arg(expectedSel.width())
                                              .arg(expectedSel.height()));
    };
    auto checkCanvasVisible = [&] {
      const QRect area(canvas->origin(),
                       QSize(e.d.w * canvas->zoom, e.d.h * canvas->zoom));
      CHECK(!area.intersected(canvas->rect().adjusted(22, 22, 0, 0)).isEmpty());
    };
    auto resizeDoc = [&](int w, int h) {
      QTimer::singleShot(0, &e, [w, h] {
        auto *dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        CHECK(dlg);
        auto spins = dlg->findChildren<QSpinBox *>();
        CHECK(spins.size() >= 2);
        spins[0]->setValue(w);
        spins[1]->setValue(h);
        dlg->accept();
      });
      e.sizeDialog(false);
    };

    // Reusing the untouched initial empty tab resets it to fit and unselected.
    canvas->scale(4, canvas->rect().center());
    dragPan(canvas, QPoint(24, -12));
    canvas->selection = QRect(2, 2, 5, 5);
    e.newTab(Document(32, 32), QStringLiteral("TabA.sprixion"));
    QApplication::processEvents();
    CHECK(e.bar->count() == 1 && e.active == 0);
    const int fitZoomA0 = std::clamp(
        std::min((canvas->width() - 64) / 32, (canvas->height() - 64) / 32), 1,
        96);
    CHECK(canvas->zoom == fitZoomA0 &&
          canvasPan(*canvas, e.d) == QPoint(0, 0) &&
          canvas->selection.isEmpty());
    checkLabels({});

    // Give Tab A content so newTab opens a second tab instead of reusing it.
    e.change([&] { e.s.cel().set(1, 1, red); });
    e.saved = e.s.revision;
    e.updateTitle();

    // 1. Two-tab round trip with distinct zoom, pan, and selection.
    const uint64_t revA = e.s.revision;
    const uint64_t savedA = e.saved;
    const QString titleA = e.bar->tabText(0);
    canvas->scale(5, canvas->rect().center());
    const QPoint panBeforeDragA = canvasPan(*canvas, e.d);
    dragPan(canvas, QPoint(45, -25));
    const QRect selA(3, 4, 7, 5);
    canvas->selection = selA;
    canvas->selectionChanged();
    const int zoomA = canvas->zoom;
    const QPoint panA = canvasPan(*canvas, e.d);
    CHECK(zoomA == fitZoomA0 + 5 && panA == panBeforeDragA + QPoint(45, -25) &&
          canvas->selection == selA);
    CHECK(e.s.revision == revA && e.saved == savedA &&
          e.bar->tabText(0) == titleA);
    checkLabels(selA);

    // Open Tab B (48x24); it must start fit and unselected, without dirtying A.
    e.newTab(Document(48, 24), QStringLiteral("TabB.sprixion"));
    CHECK(e.bar->count() == 2 && e.active == 1);
    CHECK(canvas->selection.isEmpty());
    CHECK(canvasPan(*canvas, e.d) == QPoint(0, 0));
    const int fitZoomB = std::clamp(
        std::min((canvas->width() - 64) / 48, (canvas->height() - 64) / 24), 1,
        96);
    CHECK(canvas->zoom == fitZoomB);
    QApplication::processEvents();
    CHECK(canvas->zoom == fitZoomB && canvasPan(*canvas, e.d) == QPoint(0, 0) &&
          canvas->selection.isEmpty());
    CHECK(e.tabs[0].history.current.revision == revA &&
          e.tabs[0].saved == savedA && !e.bar->tabText(0).endsWith(" *"));

    const uint64_t revB = e.s.revision;
    const uint64_t savedB = e.saved;
    canvas->scale(3, canvas->rect().center());
    dragPan(canvas, QPoint(-60, 30));
    const QRect selB(10, 5, 12, 8);
    canvas->selection = selB;
    canvas->selectionChanged();
    const int zoomB = canvas->zoom;
    const QPoint panB = canvasPan(*canvas, e.d);
    CHECK(zoomB != zoomA && panB != panA && selB != selA);
    checkLabels(selB);

    // Switch back to Tab A via switchTo and process events.
    e.switchTo(0);
    QApplication::processEvents();
    CHECK(canvas->zoom == zoomA && canvasPan(*canvas, e.d) == panA &&
          canvas->selection == selA);
    CHECK(e.s.revision == revA && e.saved == savedA &&
          !e.bar->tabText(0).endsWith(" *"));
    checkLabels(selA);

    // Switch to Tab B via QTabBar signal and process events.
    e.bar->setCurrentIndex(1);
    QApplication::processEvents();
    CHECK(canvas->zoom == zoomB && canvasPan(*canvas, e.d) == panB &&
          canvas->selection == selB);
    CHECK(e.s.revision == revB && e.saved == savedB &&
          !e.bar->tabText(1).endsWith(" *"));
    checkLabels(selB);

    // 2. Fresh Tab C has no state leakage; closing it restores Tab B.
    e.newTab(Document(16, 16), QStringLiteral("TabC.sprixion"));
    QApplication::processEvents();
    const int fitZoomC = std::clamp(
        std::min((canvas->width() - 64) / 16, (canvas->height() - 64) / 16), 1,
        96);
    CHECK(e.bar->count() == 3 && e.active == 2);
    CHECK(canvas->zoom == fitZoomC && canvasPan(*canvas, e.d) == QPoint(0, 0) &&
          canvas->selection.isEmpty());
    checkLabels({});

    e.closeTab(2);
    QApplication::processEvents();
    CHECK(e.bar->count() == 2 && e.active == 1);
    CHECK(canvas->zoom == zoomB && canvasPan(*canvas, e.d) == panB &&
          canvas->selection == selB);
    checkLabels(selB);

    // Save/load round trip does not persist view state.
    const QString pathA = dir.filePath(QStringLiteral("tabA.sprixion"));
    save(e.tabs[0].history.current.doc, pathA);
    e.closeTab(0);
    QApplication::processEvents();
    CHECK(e.bar->count() == 1 && e.active == 0);
    CHECK(canvas->zoom == zoomB && canvasPan(*canvas, e.d) == panB &&
          canvas->selection == selB);
    checkLabels(selB);

    e.newTab(load(pathA), QStringLiteral("tabA"), pathA);
    QApplication::processEvents();
    const int fitZoomA = std::clamp(
        std::min((canvas->width() - 64) / 32, (canvas->height() - 64) / 32), 1,
        96);
    CHECK(canvas->zoom == fitZoomA && canvasPan(*canvas, e.d) == QPoint(0, 0) &&
          canvas->selection.isEmpty());
    checkLabels({});

    // Closing the last remaining tab reuses it fit and unselected.
    e.closeTab(1);
    QApplication::processEvents();
    CHECK(e.bar->count() == 1 && e.active == 0);
    canvas->scale(4, canvas->rect().center());
    dragPan(canvas, QPoint(35, 15));
    canvas->selection = QRect(1, 1, 5, 5);
    e.closeTab(0);
    QApplication::processEvents();
    CHECK(e.bar->count() == 1 && e.active == 0);
    CHECK(canvas->zoom == fitZoomA && canvasPan(*canvas, e.d) == QPoint(0, 0) &&
          canvas->selection.isEmpty());
    checkLabels({});

    // 3. Guard delayed fit against user zoom, pan, selection, and tab switch.
    e.reset(Document(32, 32), QStringLiteral("GuardZoom"));
    e.resize(1300, 760);
    canvas->scale(4, canvas->rect().center());
    const int guardZoom = canvas->zoom;
    const QPoint guardPan = canvasPan(*canvas, e.d);
    QApplication::processEvents();
    CHECK(canvas->zoom == guardZoom && canvasPan(*canvas, e.d) == guardPan);

    e.resize(1508, 824);
    QApplication::processEvents();
    e.reset(Document(32, 32), QStringLiteral("GuardPan"));
    e.resize(1200, 700);
    dragPan(canvas, QPoint(28, -14));
    const int guardPanZoom = canvas->zoom;
    const QPoint guardPanVal = canvasPan(*canvas, e.d);
    QApplication::processEvents();
    CHECK(canvas->zoom == guardPanZoom &&
          canvasPan(*canvas, e.d) == guardPanVal);

    e.resize(1508, 824);
    QApplication::processEvents();
    e.reset(Document(32, 32), QStringLiteral("GuardSel"));
    e.resize(1200, 700);
    const QRect guardSel(2, 2, 6, 6);
    const int guardSelZoom = canvas->zoom;
    const QPoint guardSelPan = canvasPan(*canvas, e.d);
    canvas->selection = guardSel;
    QApplication::processEvents();
    CHECK(canvas->selection == guardSel && canvas->zoom == guardSelZoom &&
          canvasPan(*canvas, e.d) == guardSelPan);

    // Tab switch cancels pending delayed fit for the abandoned tab.
    e.resize(1508, 824);
    QApplication::processEvents();
    e.reset(Document(32, 32), QStringLiteral("OriginTab"));
    e.change([&] { e.s.cel().set(0, 0, red); });
    e.saved = e.s.revision;
    e.updateTitle();
    QApplication::processEvents();
    canvas->scale(3, canvas->rect().center());
    dragPan(canvas, QPoint(22, -18));
    canvas->selection = QRect(4, 4, 8, 8);
    const int origZoom = canvas->zoom;
    const QPoint origPan = canvasPan(*canvas, e.d);
    const QRect origSel = canvas->selection;
    e.newTab(Document(64, 64), QStringLiteral("TransientTab"));
    CHECK(e.bar->count() == 2 && e.active == 1);
    e.switchTo(0);
    e.resize(1100, 680);
    QApplication::processEvents();
    CHECK(canvas->zoom == origZoom && canvasPan(*canvas, e.d) == origPan &&
          canvas->selection == origSel);

    // Clean back to a single 32x32 tab for resize/undo/redo clamping tests.
    e.closeTab(1);
    e.resize(1508, 824);
    QApplication::processEvents();
    e.reset(Document(32, 32), QStringLiteral("ResizeTab"));
    QApplication::processEvents();

    auto *undoAction = menuAction(e, "Edit", "Undo");
    auto *redoAction = menuAction(e, "Edit", "Redo");

    // 4a. Resize shrink preserves valid zoom/pan and clips partial selection.
    canvas->zoom = 10;
    dragPan(canvas, QPoint(30, 20));
    const QPoint validPan = canvasPan(*canvas, e.d);
    canvas->selection = QRect(12, 10, 8, 8);
    resizeDoc(16, 16);
    QApplication::processEvents();
    CHECK(e.d.w == 16 && e.d.h == 16);
    CHECK(canvas->zoom == 10 && canvasPan(*canvas, e.d) == validPan);
    CHECK(canvas->selection == QRect(12, 10, 4, 6));
    checkLabels(QRect(12, 10, 4, 6));

    undoAction->trigger();
    CHECK(e.d.w == 32 && e.d.h == 32);
    CHECK(canvas->zoom == 10 && canvasPan(*canvas, e.d) == validPan);
    CHECK(canvas->selection == QRect(12, 10, 4, 6));
    checkLabels(QRect(12, 10, 4, 6));

    redoAction->trigger();
    CHECK(e.d.w == 16 && e.d.h == 16);
    CHECK(canvas->zoom == 10 && canvasPan(*canvas, e.d) == validPan);
    CHECK(canvas->selection == QRect(12, 10, 4, 6));
    checkLabels(QRect(12, 10, 4, 6));

    // 4b. Disjoint selection cleared on shrink and stays cleared on undo.
    undoAction->trigger();
    canvas->selection = QRect(20, 20, 6, 6);
    resizeDoc(16, 16);
    CHECK(e.d.w == 16 && e.d.h == 16);
    CHECK(canvas->zoom == 10 && canvasPan(*canvas, e.d) == validPan);
    CHECK(canvas->selection.isEmpty());
    checkLabels({});

    undoAction->trigger();
    CHECK(e.d.w == 32 && e.d.h == 32 && canvas->selection.isEmpty());

    // 4c. Undo of a grow clips partial selection and clears disjoint selection.
    resizeDoc(16, 16);
    resizeDoc(32, 32); // 16 -> 32 (grow)
    canvas->selection = QRect(12, 12, 10, 8);
    undoAction->trigger(); // 32 -> 16
    CHECK(e.d.w == 16 && e.d.h == 16 &&
          canvas->selection == QRect(12, 12, 4, 4));
    redoAction->trigger(); // 16 -> 32
    CHECK(e.d.w == 32 && e.d.h == 32 &&
          canvas->selection == QRect(12, 12, 4, 4));
    canvas->selection = QRect(20, 20, 6, 6);
    undoAction->trigger(); // 32 -> 16
    CHECK(e.d.w == 16 && e.d.h == 16 && canvas->selection.isEmpty());

    // 4d. Invalid pan (off-screen & hidden under 22px rulers) is clamped so
    // some canvas remains visible inside the viewport.
    redoAction->trigger(); // 16 -> 32
    const QRect currViewport = canvas->rect().adjusted(22, 22, 0, 0);
    // Place canvas completely off the right/bottom edge.
    dragPan(canvas, QPoint(5000, 5000));
    CHECK(QRect(canvas->origin(),
                QSize(e.d.w * canvas->zoom, e.d.h * canvas->zoom))
              .intersected(currViewport)
              .isEmpty());
    resizeDoc(16, 16);
    CHECK(!QRect(canvas->origin(),
                 QSize(e.d.w * canvas->zoom, e.d.h * canvas->zoom))
               .intersected(currViewport)
               .isEmpty());

    // Place canvas completely under the 22px left/top rulers.
    const QPoint targetUnderRuler(22 - e.d.w * canvas->zoom,
                                  22 - e.d.h * canvas->zoom);
    dragPan(canvas, targetUnderRuler - canvas->origin());
    CHECK(QRect(canvas->origin(),
                QSize(e.d.w * canvas->zoom, e.d.h * canvas->zoom))
              .intersected(currViewport)
              .isEmpty());
    undoAction->trigger(); // 16 -> 32
    CHECK(!QRect(canvas->origin(),
                 QSize(e.d.w * canvas->zoom, e.d.h * canvas->zoom))
               .intersected(currViewport)
               .isEmpty());

    // 4e. Out-of-bounds zoom is clamped to existing [1, 96] limits.
    canvas->zoom = 0;
    redoAction->trigger(); // 32 -> 16
    CHECK(canvas->zoom == 1 && e.zoomLabel->text() == "100%");
    checkCanvasVisible();

    canvas->zoom = 200;
    undoAction->trigger(); // 16 -> 32
    CHECK(canvas->zoom == 96 && e.zoomLabel->text() == "9600%");
    checkCanvasVisible();
  }
};

struct PreviewPositionTest {
  static QPoint defaultAnchor(const Canvas *canvas, const PreviewPanel *p) {
    const int maxX = std::max(0, canvas->width() - p->width());
    const int maxY = std::max(0, canvas->height() - p->height());
    return {std::clamp(std::max(20, maxX - 23), 0, maxX),
            std::clamp(std::max(20, maxY - 15), 0, maxY)};
  }
  static QPoint clampPos(QPoint target, const Canvas *canvas,
                         const PreviewPanel *p) {
    const int maxX = std::max(0, canvas->width() - p->width());
    const int maxY = std::max(0, canvas->height() - p->height());
    return {std::clamp(target.x(), 0, maxX), std::clamp(target.y(), 0, maxY)};
  }
  static void dragPreview(PreviewPanel *p, QPoint delta) {
    const QPoint start(20, 10);
    QTest::mousePress(p, Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(p, start + delta);
    QTest::mouseRelease(p, Qt::LeftButton, Qt::NoModifier, start + delta);
  }
  static QAction *actionByName(Editor &e, const QString &name) {
    auto *a = e.findChild<QAction *>(name);
    if (!a)
      throw std::runtime_error("Missing action " + name.toStdString());
    return a;
  }
  static void run() {
    const QStringList keysBefore = appSettings().allKeys();
    Editor e;
    e.resize(1508, 824);
    e.show();
    e.activateWindow();
    QApplication::processEvents();

    auto *canvas = e.canvas;
    CHECK(e.preview && e.preview->isVisible());
    CHECK(e.preview->pos() == defaultAnchor(canvas, e.preview));

    // Pre-drag resize keeps the default bottom-right anchor.
    e.resize(1200, 700);
    QApplication::processEvents();
    CHECK(e.preview->pos() == defaultAnchor(canvas, e.preview));

    // Pre-drag safe bounds when canvas is barely wider/taller than preview,
    // at Canvas minimum size, and when preview is oversized in both axes.
    canvas->resize(e.preview->width() + 11, e.preview->height() + 10);
    CHECK(e.preview->pos() == QPoint(11, 10));
    const QSize savedMin = canvas->minimumSize();
    canvas->resize(160, 120);
    CHECK(e.preview->pos() == QPoint(6, 0));
    canvas->setMinimumSize(0, 0);
    canvas->resize(100, 80);
    CHECK(e.preview->pos() == QPoint(0, 0));
    canvas->setMinimumSize(savedMin);

    // Restoring size returns to default anchor.
    e.resize(1508, 824);
    QApplication::processEvents();
    CHECK(e.preview->pos() == defaultAnchor(canvas, e.preview));

    // Clicking the header without moving (or zero-delta move) does not pin.
    QTest::mousePress(e.preview, Qt::LeftButton, Qt::NoModifier,
                      QPoint(20, 10));
    QTest::mouseMove(e.preview, QPoint(20, 10));
    QTest::mouseRelease(e.preview, Qt::LeftButton, Qt::NoModifier,
                        QPoint(20, 10));
    e.resize(1250, 720);
    QApplication::processEvents();
    CHECK(e.preview->pos() == defaultAnchor(canvas, e.preview));

    // Pre-drag EN/TR rebuild preserves default anchor.
    actionByName(e, "langTR")->trigger();
    QApplication::processEvents();
    CHECK(turkish());
    CHECK(e.preview->pos() == defaultAnchor(canvas, e.preview));
    actionByName(e, "langEN")->trigger();
    QApplication::processEvents();
    CHECK(!turkish());
    CHECK(e.preview->pos() == defaultAnchor(canvas, e.preview));

    // Drag to a custom position distinct from default anchor.
    e.resize(1508, 824);
    QApplication::processEvents();
    const QPoint defaultBefore = defaultAnchor(canvas, e.preview);
    const QPoint preferred = defaultBefore - QPoint(140, 80);
    dragPreview(e.preview, preferred - e.preview->pos());
    CHECK(e.preview->pos() == preferred);
    CHECK(e.preview->pos() != defaultBefore);

    // Roomy resize preserves preferred top-left position.
    e.resize(1600, 900);
    QApplication::processEvents();
    CHECK(e.preview->pos() == preferred);

    // Window shrink clamps within canvas bounds.
    e.resize(900, 560);
    QApplication::processEvents();
    const QPoint clampedSmall = clampPos(preferred, canvas, e.preview);
    CHECK(clampedSmall != preferred);
    CHECK(e.preview->pos() == clampedSmall);
    CHECK(canvas->rect().contains(e.preview->geometry()));

    // Tiny/oversized viewport clamps preview to top-left without losing
    // preferred position.
    canvas->setMinimumSize(0, 0);
    canvas->resize(100, 80);
    CHECK(e.preview->pos() == QPoint(0, 0));
    canvas->resize(100, preferred.y() + e.preview->height() + 40);
    CHECK(e.preview->pos() == QPoint(0, preferred.y()));
    canvas->resize(preferred.x() + e.preview->width() + 40, 80);
    CHECK(e.preview->pos() == QPoint(preferred.x(), 0));
    canvas->setMinimumSize(savedMin);

    // Grow back to roomy size restores preferred top-left position.
    e.resize(1508, 824);
    QApplication::processEvents();
    CHECK(e.preview->pos() == preferred);

    // EN/TR rebuild preserves preferred position and resize clamping.
    actionByName(e, "langTR")->trigger();
    QApplication::processEvents();
    CHECK(turkish());
    CHECK(e.preview->pos() == preferred);
    e.resize(900, 560);
    QApplication::processEvents();
    CHECK(e.preview->pos() == clampPos(preferred, canvas, e.preview));
    e.resize(1508, 824);
    QApplication::processEvents();
    CHECK(e.preview->pos() == preferred);

    actionByName(e, "langEN")->trigger();
    QApplication::processEvents();
    CHECK(!turkish());
    CHECK(e.preview->pos() == preferred);

    // Session-only: no new persisted settings key and a fresh Editor uses the
    // default anchor.
    QStringList keysAfter = appSettings().allKeys();
    keysAfter.removeAll("language");
    QStringList expectedKeys = keysBefore;
    expectedKeys.removeAll("language");
    CHECK(keysAfter == expectedKeys);

    Editor fresh;
    fresh.resize(1508, 824);
    fresh.show();
    QApplication::processEvents();
    CHECK(fresh.preview->pos() == defaultAnchor(fresh.canvas, fresh.preview));
  }
};
} // namespace spr

int main(int argc, char **argv) {
  QStandardPaths::setTestModeEnabled(true);
  QTemporaryDir preferences;
  if (!preferences.isValid())
    return 1;
  for (auto format : {QSettings::NativeFormat, QSettings::IniFormat})
    QSettings::setPath(format, QSettings::UserScope, preferences.path());
  QLocale::setDefault(QLocale::English);
  QApplication app(argc, argv);
  app.setStyle("Fusion");
  try {
    drawing();
    layersAndFrames();
    history();
    files();
    shippedExamples();
    unchangedStrokes();
    canvasTools();
    mirroredShapePreview();
    editor();
    spr::PlaybackTest::run();
    spr::LockedLayerTest::run();
    spr::LockedLayerTest::celTransforms();
    spr::TabViewStateTest::run();
    spr::PreviewPositionTest::run();
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
  std::cout << "Sprixion acceptance checks passed\n";
}
