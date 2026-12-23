#include "files.h"
#include <QtCore>
#include <csignal>
#include <cstdio>
#include <sys/resource.h>
int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  QTemporaryDir dir;
  if (!dir.isValid()) {
    qWarning() << dir.errorString();
    return 1;
  }
  auto file = dir.filePath("robot.sprixion");
  spr::save(spr::walk(), file);
  auto read = [&] {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly))
      return QByteArray{};
    return f.readAll();
  };
  auto original = read();
  if (original.size() < 1000) {
    qWarning() << "Unexpected initial archive size" << original.size();
    return 2;
  }
  signal(SIGXFSZ, SIG_IGN);
  rlimit budget{500, 500};
  if (setrlimit(RLIMIT_FSIZE, &budget)) {
    std::perror("setrlimit");
    return 3;
  }
  auto changed = spr::walk();
  changed.frames[0].ms = 990;
  try {
    spr::save(changed, file);
    qWarning() << "Save succeeded despite file size limit" << read().size();
    return 4;
  } catch (const std::exception &) {
    if (read() != original || spr::load(file).frames[0].ms != 130) {
      qWarning() << "Original project changed after failed save";
      return 5;
    }
    puts("Failed write left original ZIP byte-identical and readable.");
  }
}
