#include "document.h"
#include <cmath>
namespace spr {
bool Cel::empty() const {
  for (auto &tile : tiles)
    if (tile && std::any_of(tile->begin(), tile->end(),
                            [](Pixel p) { return (p >> 24) != 0; }))
      return false;
  return true;
}
Pixel Cel::get(int x, int y) const {
  auto &p = tiles[y / side * cols + x / side];
  return p ? (*p)[y % side * side + x % side] : 0;
}
void Cel::set(int x, int y, Pixel c) {
  if (get(x, y) == c)
    return;
  auto &p = tiles[y / side * cols + x / side];
  if (!p)
    p = std::make_shared<Tile>();
  else if (p.use_count() > 1)
    p = std::make_shared<Tile>(*p);
  (*p)[y % side * side + x % side] = c;
}
size_t Cel::bytes() const {
  size_t n = tiles.size() * sizeof(tiles[0]);
  for (auto &p : tiles)
    if (p)
      n += sizeof(Tile);
  return n;
}
size_t Document::bytes() const {
  size_t n = 0;
  for (auto &f : frames)
    for (auto &c : f.cells)
      n += c.bytes() + sizeof(Cel);
  return n;
}
void Document::addFrame(int after, bool copy) {
  auto f = frames[after];
  f.id = next++;
  if (!copy)
    f.cells.assign(layers.size(), Cel(w, h));
  frames.insert(frames.begin() + after + 1, std::move(f));
}
void Document::addLayer() {
  layers.push_back({next, "Katman " + std::to_string(next)});
  next++;
  for (auto &f : frames)
    f.cells.emplace_back(w, h);
}
void Document::removeLayer(int i) {
  layers.erase(layers.begin() + i);
  for (auto &f : frames)
    f.cells.erase(f.cells.begin() + i);
}
void Document::moveLayer(int a, int b) {
  std::swap(layers[a], layers[b]);
  for (auto &f : frames)
    std::swap(f.cells[a], f.cells[b]);
}
void Document::resize(int width, int height) {
  for (auto &f : frames)
    for (auto &c : f.cells) {
      Cel out(width, height);
      for (int y = 0; y < std::min(h, height); ++y)
        for (int x = 0; x < std::min(w, width); ++x)
          out.set(x, y, c.get(x, y));
      c = std::move(out);
    }
  w = width;
  h = height;
}
Pixel Document::composite(int frame, int x, int y) const {
  Pixel dst = 0;
  for (size_t i = 0; i < layers.size(); ++i) {
    auto &l = layers[i];
    if (!l.visible)
      continue;
    auto src = frames[frame].cells[i].get(x, y);
    unsigned a = ((src >> 24) * l.opacity + 127) / 255;
    if (!a)
      continue;
    unsigned b = ((dst >> 24) * (255 - a) + 127) / 255;
    auto mix = [&](int s) {
      return ((((src >> s) & 255) * a + ((dst >> s) & 255) * b + (a + b) / 2) /
              (a + b))
             << s;
    };
    dst = ((a + b) << 24) | mix(16) | mix(8) | mix(0);
  }
  return dst;
}
void History::checkpoint() {
  past.push_back(current);
  future.clear();
  current.revision = ++serial;
  // Conservative memory budget counts shared tiles in every snapshot.
  size_t total = 0;
  int n = 0;
  for (auto i = past.rbegin(); i != past.rend(); ++i) {
    total += i->doc.bytes();
    if (n && (total > 128 * 1024 * 1024 || n >= 128))
      break;
    ++n;
  }
  while (past.size() > size_t(n))
    past.pop_front();
}
bool History::go(bool redo) {
  auto &src = redo ? future : past;
  if (src.empty())
    return false;
  (redo ? past : future).push_back(std::move(current));
  current = std::move(src.back());
  src.pop_back();
  return true;
}
void fill(Cel &c, int w, int h, Point p, Pixel color) {
  Pixel from = c.get(p.x, p.y);
  if (from == color)
    return;
  std::vector<Point> todo{p};
  c.set(p.x, p.y, color);
  while (!todo.empty()) {
    auto [x, y] = todo.back();
    todo.pop_back();
    for (Point q :
         std::array<Point, 4>{{{x - 1, y}, {x + 1, y}, {x, y - 1}, {x, y + 1}}})
      if (q.x >= 0 && q.y >= 0 && q.x < w && q.y < h &&
          c.get(q.x, q.y) == from) {
        c.set(q.x, q.y, color);
        todo.push_back(q);
      }
  }
}
void stroke(std::vector<Point> &path, Point t, bool perfect) {
  if (path.empty()) {
    path.push_back(t);
    return;
  }
  auto [x, y] = path.back();
  int dx = abs(t.x - x), dy = -abs(t.y - y), sx = x < t.x ? 1 : -1,
      sy = y < t.y ? 1 : -1, e = dx + dy;
  while (x != t.x || y != t.y) {
    int v = 2 * e;
    if (v >= dy) {
      e += dy;
      x += sx;
    }
    if (v <= dx) {
      e += dx;
      y += sy;
    }
    if (perfect && path.size() > 1) {
      auto a = path[path.size() - 2], b = path.back();
      if (abs(a.x - x) == 1 && abs(a.y - y) == 1 &&
          ((a.x == b.x && b.y == y) || (a.y == b.y && b.x == x)))
        path.pop_back();
    }
    path.push_back({x, y});
  }
}
// Original walking robot fixture. Body and feet are independent layers.
Document walk() {
  Document d(32, 32);
  d.layers[0].name = "Adımlar";
  d.addLayer();
  d.layers[1].name = "Gövde";
  for (int i = 0; i < 8; ++i) {
    if (i)
      d.addFrame(i - 1, false);
    auto &f = d.frames[i];
    f.ms = i % 2 ? 100 : 130;
    int bob = (i % 4 == 1 || i % 4 == 2) ? -1 : 0;
    Pixel ink = 0xff192039, green = 0xff50deb9, shade = 0xff238c88,
          light = 0xffbcffdb, amber = 0xffffb35b;
    auto box = [&](int l, int x, int y, int w, int h, Pixel c) {
      for (int j = y; j < y + h; j++)
        for (int k = x; k < x + w; k++)
          f.cells[l].set(k, j, c);
    };
    int step[] = {-4, -3, 0, 3, 4, 3, 0, -3};
    for (int j = 0; j < 2; ++j) {
      int s = (i + 4 * j) % 8, x = 14 + step[s], y = 24 - (s > 4 ? 2 : 0);
      box(0, x, y - 5, 4, 6, ink);
      box(0, x, y, 6, 4, ink);
      box(0, x + 1, y + 1, 4, 2, j ? amber : shade);
    }
    auto body = [&](int x, int y, int w, int h, Pixel c) {
      box(1, x, y + bob, w, h, c);
    };
    body(10, 15, 12, 8, ink);
    body(11, 16, 10, 5, shade);
    body(15, 16, 6, 4, green);
    body(14, 4, 2, 5, ink);
    body(13, 3, 4, 3, ink);
    body(14, 3, 2, 2, amber);
    body(9, 7, 14, 10, ink);
    body(7, 9, 18, 6, ink);
    body(10, 8, 12, 8, green);
    body(8, 10, 16, 4, green);
    body(10, 8, 10, 1, light);
    body(14, 10, 10, 5, ink);
    body(16, 11, 2, 3, light);
    body(21, 11, 2, 3, light);
    body(6, 11, 4, 4, ink);
    body(7, 12, 2, 2, amber);
    int a = 10 - step[i] / 2;
    body(a, 17, 5, 5, ink);
    body(a + 1, 18, 3, 3, amber);
  }
  return d;
}
} // namespace spr
