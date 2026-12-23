#include "document.h"
#include <cmath>
#include <string_view>
namespace spr {
namespace {
// Hand-drawn pixel clusters share a small steel, garnet and brass palette.
constexpr Pixel edge = 0xff201b39;
Pixel pigment(char ch) {
  switch (ch) {
  case '#':
    return edge;
  case 'n':
    return 0xff303251;
  case 'd':
    return 0xff445578;
  case 'b':
    return 0xff617fa0;
  case 'm':
    return 0xff93b5ce;
  case 's':
    return 0xffc3e1ed;
  case 'w':
    return 0xfff6ffff;
  case 'v':
    return 0xff481d40;
  case 'r':
    return 0xff902341;
  case 'c':
    return 0xffd23b47;
  case 't':
    return 0xffff6a49;
  case 'a':
    return 0xff8e4936;
  case 'g':
    return 0xffed973c;
  case 'y':
    return 0xffffdf83;
  default:
    return 0;
  }
}
void dot(Cel &c, int x, int y, Pixel p) {
  if (x >= 0 && y >= 0 && x < 64 && y < 64)
    c.set(x, y, p);
}
void stamp(Cel &c, int x, int y, std::initializer_list<std::string_view> rows) {
  for (auto row : rows) {
    int col = x;
    for (auto ch : row) {
      if (auto p = pigment(ch))
        dot(c, col, y, p);
      ++col;
    }
    ++y;
  }
}
void armor(Cel &body, int dx, int dy) {
  // Greaves and boots are planted while the upper body breathes.
  stamp(body, 16, 40,
        {".......######.....######", "......#ddnnbb#...#bddndd#",
         ".....#dbmsmbd#..#nbbmmmmd#", "....#dbmssbdn#..#nndbbmsm#",
         "....#bbmbdn##....#nddddmb#", "...#dndddn#......#nnbbdbd#",
         "...#nnnnn#........#ndbbdd#", "..#dmmmbd#........#nbmsmd#",
         "..#bssmbn#........#nbbsmd#", "..#dmbddn#........#ndnbmb#",
         ".#nnnddn#.........#nnnndd##", ".#dbbbdd##........#nbbbbbbm##",
         ".#msmmmmbb#.......#nbmsmssmsm#", "#nnddddddd#.......#nddddbbbbb#",
         "###########.......############"});
  stamp(body, 21 + dx, 25 + dy,
        {".....#############", "....#cdrvvcnmddndd##", "...#rcrrccrrnnbddddd#",
         "..#cccrrrrrrv#nnnndbb#", ".#vdnnvvrcccrrrnnnndb#",
         ".#ddbbdn###nbmmsmb#ndb#", ".#nmbbdddnndbmssmb#nnd#",
         "..#ndnnndddnbbmmbd##nd#", "...#nnnbdbbbndbdn#n#nd#",
         "...#nnddbdddnnbd#dd#nd#", "...#nnbbmbdddnnnnn###n#",
         "..##annnddddbbygd#nddn#", "..#naaaaggggyggan#ndn#",
         "..#nbbbd#yagy#ddd####", ".#dbmmmdd#gg#bdmb#", ".#bmsmbbn####ndbbd#",
         "#dbmbbdnnnnnnndddd#", "#ndddnnnnn#nnnnnnn#", ".#####n###.#######"});
  stamp(body, 19 + dx, 26 + dy,
        {"...######", "..#dmswws#", ".#bmssssmb#", "#dbmsmmmbbb#",
         "#dbbbbdddbd#", ".#nddddddn#", ".#nnbbbbn#", "..#nddddnb##",
         "..#nnbbbbmmm##", "...#nddbmssmsb##", "....#nnbbmmbbbbd#",
         ".....##nddddbbbdn#", ".......####nnnndd#", "...........######"});
  stamp(body, 23 + dx, 12 + dy,
        {"......########", "....##dbmmmsws##", "...#dbbmmsmmmsmb#",
         "..#dbbmssmbdbmsmb#", ".#dbbmssmbdbbmsmmb#", ".#dbmmmbddbmmssmbb#",
         "#ndbbbddbmsswwwsbbd#", "#nddddbmssmmmbsmddd#", "#nbmbdddddnnnbsmnnn#",
         "#nbmbdn#######sm###", "#ndbdnbm######bs#d#", ".#ndnnbmmmmmmbbbbm#",
         ".#nnndbm#mm#ms#msm#", "..#nndbm#mm#ms#msb#", "..##ndbm#mm#ms#mb#",
         "....#ndbmmmbbmmmd#", ".....##ndddddddd#", ".......#########"});
}
void cape(Cel &c, int x, int y, int wind) {
  // Wind shifts the free end more than the fastened collar.
  for (int j = 0; j < 24; ++j) {
    int a = x + 22 - (j * 11 / 23) + (wind * j / 18), b = x + 31 + j / 3;
    for (int i = a; i <= b; ++i) {
      int d = i - a;
      int end = 23 - std::abs((d + 2) % 10 - 4);
      if (j > end)
        continue;
      char ch = d == 0 || i == b || j == 0 || j == end || j == 23 ? '#'
                : d == 1                                          ? 't'
                : d == 2                                          ? 'c'
                : d < 6                                           ? 'r'
                : d < 12 ? 'v'
                         : (d % 9 > 5 ? 'r' : 'v');
      dot(c, i, y + j, pigment(ch));
    }
  }
}
void blade(Cel &c, int x, int y, double angle) {
  double sn = std::sin(angle), cs = std::cos(angle);
  for (int j = 0; j < 64; ++j)
    for (int i = 0; i < 64; ++i) {
      double along = (i - x) * cs + (j - y) * sn;
      double across = (j - y) * cs - (i - x) * sn;
      double width = std::abs(across);
      char ink = ' ';
      if (along > 0 && along < 25) {
        double limit = std::min(3.35, (25 - along) * .76);
        if (width <= limit)
          ink = width > limit - 1 ? '#'
                : across < -1     ? 'w'
                : across < 0      ? 's'
                : across < 1      ? 'm'
                                  : 'b';
      }
      if (along >= -10 && along < 0 && width <= 1.8)
        ink = width > .9 ? '#' : 'a';
      if (width < 7 && std::abs(along - width * .27) < 2.1)
        ink = width > 6 || std::abs(along - width * .27) > 1.2 ? '#'
              : along > width * .27                            ? 'y'
                                                               : 'g';
      if (width < 2.4 && std::abs(along + 10) < 2)
        ink = width > 1.3 || std::abs(along + 10) > 1 ? '#' : 'g';
      if (ink != ' ')
        dot(c, i, j, pigment(ink));
    }
  auto hx = x - int(std::round(6 * cs)), hy = y - int(std::round(6 * sn));
  stamp(c, hx - 4, hy - 4,
        {"..####", ".#ssmb#", "#mssmmb#", "#bmmmbbd#", "#dbbbddn#", ".#ndddn#",
         "..#####"});
}
} // namespace
Document knight() {
  Document d(64, 64);
  d.layers[0].name = "BG Ref";
  d.layers[0].visible = false;
  for (auto name :
       {"Shadow", "Cape", "Hero Body", "Weapon (Sword)", "FX / Slash"}) {
    d.addLayer();
    d.layers.back().name = name;
  }
  d.layers[1].opacity = 128;
  struct Pose {
    int x, y, wind, angle, ms;
  };
  constexpr Pose poses[] = {{0, 0, 1, -49, 125},   {0, 1, 2, -48, 125},
                            {-1, 1, 0, -46, 125},  {0, 0, -1, -45, 100},
                            {-2, -1, 2, -99, 120}, {1, 0, 0, -63, 70},
                            {2, 1, -2, -16, 75},   {1, 1, -2, 17, 125},
                            {-3, 2, 3, -65, 90},   {-1, 1, 1, -51, 135}};
  for (int i = 0; i < 10; ++i) {
    if (i)
      d.addFrame(i - 1, false);
    auto [x, y, wind, angle, ms] = poses[i];
    auto &f = d.frames[i];
    f.ms = ms;
    f.tag = i < 4 ? "Idle" : i < 8 ? "Attack" : "Hit";
    auto &cells = f.cells;
    for (int u = -18; u <= 18; ++u)
      for (int v = -2; v <= 2; ++v)
        if (u * u + v * v * 65 < 330)
          cells[1].set(31 + u, 54 + v, edge);
    cape(cells[2], x, 27 + y, wind);
    armor(cells[3], x, y);
    int gx = i == 6 || i == 7 ? 37 : 42;
    blade(cells[4], gx, 37 + y, angle * 0.0174532925199433);
    if (i == 5 || i == 6 || i == 7) {
      for (int a = 0; a < 65; ++a) {
        double theta = (angle - a) * 0.0174532925199433;
        for (int r = 22; r <= 24 - a / 26; ++r)
          dot(cells[5], gx + std::lround(r * std::cos(theta)),
              37 + y + std::lround(r * std::sin(theta)),
              r == 23 ? 0xfff3ffff : 0xa365d5ff);
      }
    }
    if (i == 8)
      stamp(cells[5], 41, 16,
            {"...y...", "...w...", "..ywy..", "yywwwyy", "..ywy..", "...w...",
             "...y..."});
  }
  return d;
}
} // namespace spr
