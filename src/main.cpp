#include "editor.h"
#include "language.h"
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  QApplication::setApplicationName("Sprixion");
  QApplication::setApplicationVersion(SPRIXION_VERSION);
  app.setStyle("Fusion");
  spr::Editor editor;
  if (app.arguments().contains("--knight"))
    editor.example();
  else if (app.arguments().contains("--demo"))
    editor.reset(spr::walk(), spr::tr2("Robot walk", "Robot yürüyüşü"));
  else if (app.arguments().size() > 1 && !app.arguments()[1].startsWith("-")) {
    const QFileInfo input(app.arguments()[1]);
    const QString path = input.absoluteFilePath();
    const bool png = input.suffix().compare("png", Qt::CaseInsensitive) == 0;
    try {
      editor.reset(png ? spr::importPng(path) : spr::load(path),
                   input.completeBaseName(), png ? QString() : path);
    } catch (const std::exception &e) {
      QMessageBox::warning(&editor,
                           spr::tr2("Cannot open file", "Dosya açılamadı"),
                           QString::fromUtf8(e.what()));
    }
  }
  editor.show();
  if (app.arguments().contains("--smoke-test"))
    QTimer::singleShot(500, &app, &QApplication::quit);
  return app.exec();
}
