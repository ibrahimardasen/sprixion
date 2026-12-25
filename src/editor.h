#pragma once
#include "canvas.h"
#include "panels.h"
#include "timeline.h"
namespace spr {
struct Project {
  History history;
  QString file, caption;
  uint64_t saved = 0;
  Canvas::View view;
};
class Editor : public QMainWindow, private Project {
  friend struct PlaybackTest;
  friend struct LockedLayerTest;
  friend struct TabViewStateTest;
  friend struct PreviewPositionTest;
  State &s = history.current;
  Document &d = s.doc;
  std::vector<Project> tabs{1};
  int active = 0;
  Canvas *canvas = nullptr;
  PreviewPanel *preview = nullptr;
  PalettePanel *colors;
  Timeline *frames;
  QTabBar *bar;
  QSplitter *split;
  QWidget *paletteDock, *timeDock, *tools;
  QPushButton *play, *toolName, *previewToggle;
  QSpinBox *duration, *alpha;
  QLabel *status, *coords, *dimensions, *counter, *colorLabel, *zoomLabel;
  QTimer timer;
  std::function<qint64()> playbackNow;
  qint64 playbackDeadline = 0;
  uint64_t viewToken = 0;
  bool updating = false, loop = true;
  bool draggingPreview = false, previewMoved = false;
  QPoint previewOffset, previewPos;
  void build();
  void placePreview();
  void updateTitle();
  void notifyError(const std::exception &);
  void refresh();
  void stop();
  void showFrame(int);
  void playFrame(int);
  void change(std::function<void()>);
  void newTab(Document, QString, QString path = {});
  void switchTo(int);
  void closeTab(int);
  void togglePlay();
  void turn(int);
  void clearSelection();
  bool rejectLocked();
  void tag();
  bool confirm();
  bool store(bool as = false);
  void open();
  void sizeDialog(bool create);
  void output(bool sheet);
  void choose(Pixel);
  void closeEvent(QCloseEvent *) override;
  bool eventFilter(QObject *, QEvent *) override;

public:
  Editor();
  void reset(Document, QString name = {}, QString path = {});
  void example();
};
} // namespace spr
