#pragma once
#include <QLocale>
#include <QSettings>
#include <QString>
namespace spr {
inline QSettings appSettings() {
  return QSettings(QSettings::IniFormat, QSettings::UserScope, "Sprixion",
                   "Sprixion");
}
inline bool &turkish() {
  static bool active =
      appSettings()
          .value("language",
                 QLocale::system().language() == QLocale::Turkish ? "tr" : "en")
          .toString() == "tr";
  return active;
}
inline QString tr2(const char *en, const char *tr) {
  return QString::fromUtf8(turkish() ? tr : en);
}
} // namespace spr
