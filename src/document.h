#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <vector>
namespace spr {
using Pixel = std::uint32_t; // straight alpha ARGB
struct Point {
  int x, y;
  bool operator==(const Point &) const = default;
};
class Cel {
  static constexpr int side = 32;
  using Tile = std::array<Pixel, side * side>;
  int cols;
  std::vector<std::shared_ptr<Tile>> tiles;

public:
  Cel(int w, int h)
      : cols((w + side - 1) / side), tiles(cols * ((h + side - 1) / side)) {}
  bool empty() const;
  Pixel get(int x, int y) const;
  void set(int x, int y, Pixel color);
  size_t bytes() const;
};
struct Layer {
  int id;
  std::string name;
  bool visible = true;
  int opacity = 255;
  bool locked = false;
};
struct Frame {
  int id, ms;
  std::vector<Cel> cells;
  std::string tag{};
};
struct Document {
  int w, h, next = 3;
  std::vector<Layer> layers{{1, "Katman 1"}};
  std::vector<Frame> frames;
  Document(int w = 32, int h = 32)
      : w(w), h(h), frames{{2, 120, {Cel(w, h)}}} {}
  void addFrame(int after, bool copy);
  void addLayer();
  void removeLayer(int index);
  void moveLayer(int from, int to);
  void resize(int width, int height);
  Pixel composite(int frame, int x, int y) const;
  size_t bytes() const;
};
struct State {
  Document doc;
  int frame = 0, layer = 0;
  uint64_t revision = 0;
  Cel &cel() { return doc.frames[frame].cells[layer]; }
};
class History {
  std::deque<State> past, future;
  uint64_t serial = 0;

public:
  State current;
  void checkpoint();
  bool go(bool redo);
  bool can(bool redo) const { return !(redo ? future : past).empty(); }
};
void fill(Cel &, int w, int h, Point, Pixel);
void stroke(std::vector<Point> &path, Point target, bool perfect);
Document walk();
Document knight();
} // namespace spr
