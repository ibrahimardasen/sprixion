#include "icons.h"
#include <QHash>
#include <QPainter>
#include <QSvgRenderer>
namespace spr {
QIcon icon(QString name) {
  static const QHash<QString, QString> paths = {
      {"pen", "M3 21l5-1L21 7l-4-4L4 16z M5 15l4 4m5-13 4 4M7 16l8-8"},
      {"erase", "M3 14l11-11 7 7-11 11H8zM7 10l7 7M9 21h12"},
      {"bucket", "M2 13L12 3l9 9-9 9H9zM4 4l9 9M3 13h16M21 16q-4 6 0 6t0-6z"},
      {"pick", "M3 21l1-5L17 3q4-1 4 3L8 19zM10 7l7 7"},
      {"hand", "M6 13V6a1.6 1.6 0 0 1 3 0v6-9a1.6 1.6 0 0 1 3 0v9-8a1.6 1.6 0 "
               "0 1 3 0v8-6a1.6 1.6 0 0 1 3 0v9l-3 6H8L2 13q0-3 4 0z"},
      {"line", "M3 21L21 3"},
      {"rect", "M2 4H22V20H2Z"},
      {"ellipse", "M2 12a10 8 0 1 0 20 0a10 8 0 1 0 -20 0"},
      {"select",
       "M3 6V3h3m4 0h4m4 0h3v3m0 4v4m0 4v3h-3m-4 0h-4m-4 0H3v-3m0-4v-4"},
      {"move",
       "M12 2v20M2 12h20M8 6l4-4 4 4M8 18l4 4 4-4M6 8l-4 4 4 4M18 8l4 4-4 4"},
      {"new", "M5 21V2h10l5 5v5m-6-10v6h6m-9 10h10m-5-5v10M5 21h4"},
      {"dup", "M8 8h13v13H8ZM4 16H3V3h13v1"},
      {"del", "M6 7l1 14h10l1-14M4 5h16M9 5V2h6v3M10 10v8m4-8v8"},
      {"up", "M12 21V3M4 11l8-8 8 8"},
      {"down", "M12 3v18M4 13l8 8 8-8"},
      {"play", "M6 3l15 9-15 9z"},
      {"pause", "M6 4h4v16H6zM14 4h4v16h-4z"},
      {"prev", "M16 4l-11 8 11 8zM20 4v16"},
      {"next", "M8 4l11 8-11 8zM4 4v16"},
      {"start", "M20 4L8 12l12 8zM4 4v16"},
      {"end", "M4 4l12 8-12 8zM20 4v16"},
      {"loop", "M19 7H7q-5 0-5 6M15 3l5 4-5 4M5 17h12q5 0 5-6M9 13l-5 4 5 4"},
      {"onion", "M14 2a7 7 0 1 1 0 14a7 7 0 1 1 0-14M5 8a8 8 0 0 0 11 11M2 "
                "12a10 10 0 0 0 10 10"},
      {"plus", "M12 3v18M3 12h18"},
      {"tag", "M2 3h10l10 10-9 9L2 11zM7 7h1v1H7z"},
      {"zoom", "M10 3a7 7 0 1 0 .01 0M15 15l7 7"},
      {"minus", "M10 3a7 7 0 1 0 .01 0M15 15l7 7M7 10h6"},
      {"magnify", "M10 3a7 7 0 1 0 .01 0M15 15l7 7M7 10h6M10 7v6"},
      {"home", "M2 11l10-9 10 9h-3v10h-5v-7h-4v7H5V11z"},
      {"grid", "M5 1v22M12 1v22M19 1v22M1 5h22M1 12h22M1 19h22"},
      {"mirror", "M12 1v22M3 5l6 7-6 7zM21 5l-6 7 6 7z"},
      {"preview", "M2 3h20v17H2zM5 15l5-5 5 5h4M16 8h1"},
      {"layout", "M2 3h20v18H2zM2 15h20M7 3v12M19 3v12"},
      {"timeline", "M2 4h20v16H2zM3 9h18M3 14h18M10 5v14M16 5v14"},
      {"save", "M3 3h14l4 4v14H3zM7 3v6h9V3M7 21v-8h10v8"},
      {"flip", "M2 11l6-6v12zM22 11l-6-6v12zM12 2v20"},
      {"rotate", "M3 10a9 9 0 1 1 2 8M3 3v7h7"},
      {"open", "M2 19V4h7l2 3h10v3M3 19l3-8h16l-3 8z"}};
  bool filled =
      QStringList{"start", "end", "prev", "next", "play", "pause", "home"}
          .contains(name);
  QSvgRenderer renderer(
      QString(
          "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24'><path "
          "stroke='#d2d2d2' stroke-width='1.8' stroke-linejoin='round' "
          "stroke-linecap='round' fill='%1' d='%2'/></svg>")
          .arg(filled ? "#d2d2d2" : "none", paths.value(name))
          .toUtf8());
  QPixmap pix(48, 48);
  pix.fill(Qt::transparent);
  QPainter p(&pix);
  renderer.render(&p);
  p.end();
  pix.setDevicePixelRatio(2);
  return QIcon(pix);
}
} // namespace spr
