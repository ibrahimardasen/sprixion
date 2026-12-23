#include "files.h"
#include <QtCore>
#include <csignal>
#include <sys/resource.h>
int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  QTemporaryDir dir;
  if (!dir.isValid())
    return 1;
  auto file = dir.filePath("robot.sprixion");
  spr::save(spr::walk(), file);
  auto read = [&] {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly))
      return QByteArray{};
    return f.readAll();
  };
  auto original = read();
  if (original.size() < 1000)
    return 2;
  signal(SIGXFSZ, SIG_IGN);
  rlimit budget{500, 500};
  if (setrlimit(RLIMIT_FSIZE, &budget))
    return 3;
  auto changed = spr::walk();
  changed.frames[0].ms = 990;
  try {
    spr::save(changed, file);
    return 4;
  } catch (const std::exception &) {
    if (read() != original || spr::load(file).frames[0].ms != 130)
      return 5;
    puts("Failed write left original ZIP byte-identical and readable.");
  }
}
