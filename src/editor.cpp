#include "editor.h"
#include "icons.h"
#include "language.h"
#include <chrono>
namespace spr {
class DocumentTabs final : public QTabBar {
protected:
  void paintEvent(QPaintEvent *event) override {
    QTabBar::paintEvent(event);
    if (currentIndex() < 0)
      return;
    auto r = tabRect(currentIndex());
    QPainter p(this);
    p.fillRect(r.left() + 3, 1, r.width() - 6, 3, QColor("#509af2"));
  }
  void tabInserted(int i) override {
    QTabBar::tabInserted(i);
    auto *b = new QPushButton("×", this);
    b->setFixedSize(19, 20);
    b->setStyleSheet("font-size:18px;color:#bebebe");
    b->setFocusPolicy(Qt::NoFocus);
    setTabButton(i, QTabBar::RightSide, b);
    connect(b, &QPushButton::clicked, this, [this, b] {
      for (int j = 0; j < count(); ++j)
        if (tabButton(j, QTabBar::RightSide) == b) {
          emit tabCloseRequested(j);
          break;
        }
    });
  }
};

// Keep the platform's hit targets but give the controls consistent dark-theme
// icons.
class StepBox final : public QSpinBox {
public:
  StepBox() { setButtonSymbols(QAbstractSpinBox::PlusMinus); }

protected:
  void paintEvent(QPaintEvent *event) override {
    QSpinBox::paintEvent(event);
    QStyleOptionSpinBox opt;
    initStyleOption(&opt);
    QPainter p(this);
    for (auto control : {QStyle::SC_SpinBoxUp, QStyle::SC_SpinBoxDown}) {
      const QRect area =
          style()->subControlRect(QStyle::CC_SpinBox, &opt, control, this);
      if (area.isEmpty())
        continue;
      const bool up = control == QStyle::SC_SpinBoxUp;
      const bool enabled =
          stepEnabled().testFlag(up ? StepUpEnabled : StepDownEnabled);
      const bool active = enabled && opt.activeSubControls.testFlag(control);
      p.fillRect(area, active ? QColor("#305788") : QColor("#353535"));
      const QColor ink = enabled ? QColor("#eff8ff") : QColor("#a5b2c9");
      const auto center = area.center();
      p.fillRect(center.x() - 3, center.y(), 7, 1, ink);
      if (up)
        p.fillRect(center.x(), center.y() - 3, 1, 7, ink);
    }
  }
};
static QHBoxLayout *row(QWidget *w, int gap = 3) {
  auto *l = new QHBoxLayout(w);
  l->setSpacing(gap);
  l->setContentsMargins(0, 0, 0, 0);
  return l;
}
static QVBoxLayout *column(QWidget *w) {
  auto *l = new QVBoxLayout(w);
  l->setSpacing(0);
  l->setContentsMargins(0, 0, 0, 0);
  return l;
}
static QLabel *label(QBoxLayout *l, QString text) {
  auto *v = new QLabel(text);
  l->addWidget(v);
  return v;
}
static void divider(QBoxLayout *l) {
  auto *v = label(l, "");
  v->setFixedSize(1, 21);
  v->setStyleSheet("background:#484848");
}
static QPushButton *button(QLayout *l, QString art, QString tip,
                           std::function<void()> fn, QString key = {}) {
  auto *b = new QPushButton;
  b->setIcon(icon(art));
  b->setIconSize({20, 20});
  b->setFixedSize(31, 30);
  b->setFocusPolicy(Qt::NoFocus);
  b->setCursor(Qt::PointingHandCursor);
  b->setAccessibleName(tip);
  b->setToolTip(tip + (key.isEmpty() ? "" : "  ·  " + key));
  if (!key.isEmpty())
    b->setShortcut(QKeySequence(key));
  QObject::connect(b, &QPushButton::clicked, b, fn);
  if (l)
    l->addWidget(b);
  return b;
}
static QWidget *strip(QVBoxLayout *parent, int height, QString id) {
  auto *w = new QWidget;
  w->setObjectName(id);
  w->setFixedHeight(height);
  parent->addWidget(w);
  return w;
}
static QSpinBox *field(QBoxLayout *layout, int min, int max, int value, int w,
                       QString suffix = {}) {
  auto *box = new StepBox;
  box->setRange(min, max);
  box->setKeyboardTracking(false);
  box->setValue(value);
  box->setFixedSize(w, 28);
  box->setSuffix(suffix);
  layout->addWidget(box);
  return box;
}
static qint64 monotonicMs() {
  using namespace std::chrono;
  return static_cast<qint64>(
      duration_cast<milliseconds>(steady_clock::now().time_since_epoch())
          .count());
}
Editor::Editor() : playbackNow(monotonicMs) {
  resize(1508, 824);
  auto dark = palette();
  for (auto role : {QPalette::Window, QPalette::Button, QPalette::Base})
    dark.setColor(role, QColor("#262626"));
  for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText,
                    QPalette::HighlightedText})
    dark.setColor(role, QColor("#e1e1e1"));
  dark.setColor(QPalette::Highlight, QColor("#38577e"));
  setPalette(dark);
  setStyleSheet(R"(
 QMainWindow,QWidget#root,QDialog,QMenuBar,QMenu,QToolBar{background:#272727}
 QWidget{color:#dedede;font-size:15px}
 QMenuBar{border-bottom:1px solid #161616}
 QMenuBar::item{padding:5px 9px;font-size:15px}
 QMenu::item{padding:5px 30px 5px 16px}
 QMenu::item:selected,QMenuBar::item:selected{background:#375980}
 QMenu::separator{height:1px;background:#484848;margin:3px}
 QWidget#tabs{background:#242424;border-bottom:1px solid #484848}
 QWidget#header{background:#303030;border:1px solid #454545}
 QWidget#toolbar,QWidget#footer{background:#272727;border-bottom:1px solid #414141}
 QWidget#footer{border-top:1px solid #444;}
 QSplitter::handle{background:#151515}
 QSplitter::handle:hover{background:#4377b0}
 QTabBar::tab{background:#262626;color:#b9b9b9;padding:5px 10px;border:1px solid #383838;border-top:2px solid transparent;min-width:100px;}
 QTabBar::tab:selected{background:#2a2a2a;color:#eee;border-top:2px solid #529bea;border-top-left-radius:6px;border-top-right-radius:6px}
 QPushButton{background:transparent;border:1px solid transparent;border-radius:4px;padding:0;}
 QPushButton:hover{background:#414141;border:1px solid #525252}
 QPushButton:checked{background:#2c4058;border:1px solid #559eee}
 QPushButton[caption="true"],QDialog QPushButton,QMessageBox QPushButton{border:1px solid #555;background:#353535;padding:3px 7px}
 QPushButton[caption="true"]:hover,QDialog QPushButton:hover{background:#484848}
 QSpinBox,QLineEdit,QComboBox{background:#212121;border:1px solid #4a4a4a;border-radius:4px;padding:3px 5px}
 QComboBox QAbstractItemView{background:#282828;selection-background-color:#38577e}
 QSlider::groove:horizontal{height:4px;background:#505050;border-radius:2px}
 QSlider::sub-page:horizontal{background:#498bd6}
 QSlider::handle:horizontal{background:#424242;border:1px solid #888;width:14px;margin:-6px 0;border-radius:7px}
 QToolTip{background:#282828;color:#ddd;border:1px solid #555}
 )");
  timer.setSingleShot(true);
  timer.setTimerType(Qt::PreciseTimer);
  connect(&timer, &QTimer::timeout, this, [this] {
    if (!loop && s.frame == int(d.frames.size()) - 1) {
      stop();
      return;
    }
    playFrame((s.frame + 1) % d.frames.size());
  });
  build();
  reset(Document());
}
void Editor::build() {
  if (canvas) {
    stop();
    canvas->removeEventFilter(this);
    preview->removeEventFilter(this);
    delete preview;
    draggingPreview = false;
    canvas->setParent(nullptr);
    delete takeCentralWidget();
    delete menuBar();
  }
  auto *root = new QWidget;
  root->setObjectName("root");
  setCentralWidget(root);
  auto *layout = column(root);
  if (!canvas) {
    canvas = new Canvas(s);
    canvas->color = 0xff4ea1f3;
    canvas->grid = false;
  }
  auto *fileMenu = menuBar()->addMenu(tr2("&File", "&Dosya"));
  auto *edit = menuBar()->addMenu(tr2("&Edit", "Dü&zenle"));
  auto *sprite = menuBar()->addMenu("Sprite");
  auto *layer = menuBar()->addMenu(tr2("&Layer", "&Katman"));
  auto *frame = menuBar()->addMenu(tr2("F&rame", "Ka&re"));
  auto *select = menuBar()->addMenu(tr2("&Select", "&Seç"));
  auto *view = menuBar()->addMenu(tr2("&View", "&Görünüm"));
  auto *help = menuBar()->addMenu(tr2("&Help", "&Yardım"));
  auto action = [](QMenu *m, QString text, QString key,
                   std::function<void()> fn) {
    auto *a = m->addAction(text);
    if (!key.isEmpty())
      a->setShortcut(QKeySequence(key));
    QObject::connect(a, &QAction::triggered, m, fn);
    return a;
  };
  action(fileMenu, tr2("New…", "Yeni…"), "Ctrl+N",
         [this] { sizeDialog(true); });
  action(fileMenu, tr2("Open project or PNG…", "Proje veya PNG aç…"), "Ctrl+O",
         [this] { open(); });
  action(fileMenu, tr2("Save", "Kaydet"), "Ctrl+S", [this] { store(); });
  action(fileMenu, tr2("Save as…", "Farklı kaydet…"), "Ctrl+Shift+S",
         [this] { store(true); });
  fileMenu->addSeparator();
  action(fileMenu, tr2("Export frame as PNG…", "Kareyi PNG olarak aktar…"),
         "Ctrl+E", [this] { output(false); });
  action(fileMenu, tr2("Export sheet and JSON…", "Sprite sheet ve JSON aktar…"),
         "Ctrl+Shift+E", [this] { output(true); });
  fileMenu->addSeparator();
  action(fileMenu, tr2("Example · Knight", "Örnek · Şövalye"), "",
         [this] { example(); });
  action(fileMenu, tr2("Example · Robot walk", "Örnek · Robot yürüyüşü"), "",
         [this] { newTab(walk(), "Robot"); });
  action(fileMenu, tr2("Close tab", "Sekmeyi kapat"), "Ctrl+W",
         [this] { closeTab(active); });
  auto undo = [this](bool redo) {
    stop();
    if (history.go(redo)) {
      canvas->clampView();
      refresh();
    }
  };
  action(edit, tr2("Undo", "Geri al"), "Ctrl+Z", [=] { undo(false); });
  action(edit, tr2("Redo", "Yinele"), "Ctrl+Shift+Z", [=] {
    undo(true);
  })->setShortcuts({QKeySequence("Ctrl+Shift+Z"), QKeySequence("Ctrl+Y")});
  auto *lang = edit->addMenu(tr2("Language", "Dil"));
  auto *languages = new QActionGroup(lang);
  for (bool tr : {false, true}) {
    auto *a = action(lang, tr ? "Türkçe" : "English", "", [this, tr] {
      if (tr == turkish())
        return;
      QTimer::singleShot(0, this, [this, tr] {
        auto sizes = split->sizes();
        bool hidePreview = preview->isHidden(),
             hideColors = paletteDock->isHidden(),
             hideTime = timeDock->isHidden();
        turkish() = tr;
        appSettings().setValue("language", tr ? "tr" : "en");
        build();
        split->setSizes(sizes);
        preview->setHidden(hidePreview);
        paletteDock->setHidden(hideColors);
        timeDock->setHidden(hideTime);
        refresh();
      });
    });
    a->setCheckable(true);
    languages->addAction(a);
    a->setChecked(tr == turkish());
    a->setObjectName(tr ? "langTR" : "langEN");
  }
  action(sprite, tr2("Canvas size…", "Tuval boyutu…"), "Ctrl+Alt+C",
         [this] { sizeDialog(false); });
  const QString flipLabel =
      tr2("Flip active cel horizontally", "Etkin hücreyi yatay çevir");
  const QString rotateLabel =
      tr2("Rotate active cel 180°", "Etkin hücreyi 180° döndür");
  action(sprite, flipLabel, "", [this] { turn(0); });
  action(sprite, rotateLabel, "", [this] { turn(1); });
  action(select, tr2("Select all", "Tümünü seç"), "Ctrl+A", [this] {
    canvas->selection = QRect(0, 0, d.w, d.h);
    canvas->update();
  });
  action(select, tr2("Deselect", "Seçimi kaldır"), "Ctrl+Shift+A", [this] {
    canvas->selection = {};
    canvas->update();
  });
  action(select, tr2("Clear selection", "Seçilen alanı sil"), "Delete",
         [this] { clearSelection(); });
  action(view, tr2("Fit canvas", "Tuvali sığdır"), "F",
         [this] { canvas->fit(); });
  for (int dir : {-1, 1})
    action(view,
           dir < 0 ? tr2("Zoom out", "Uzaklaştır")
                   : tr2("Zoom in", "Yakınlaştır"),
           dir < 0 ? "-" : "+",
           [this, dir] { canvas->scale(dir, canvas->rect().center()); });
  action(help, tr2("About Sprixion", "Sprixion hakkında"), "", [this] {
    QMessageBox::about(
        this, "Sprixion",
        "Sprixion " SPRIXION_VERSION "\n" +
            tr2("Pixel art and animation", "Piksel çizimi ve animasyon"));
  });
  auto *tabrow = row(strip(layout, 34, "tabs"), 3);
  auto *home = button(tabrow, "home", tr2("Start", "Başlangıç"), [] {});
  home->setText(tr2(" Home", " Ana sayfa"));
  home->setFixedWidth(turkish() ? 108 : 86);
  home->setMenu(fileMenu);
  home->setStyleSheet("QPushButton::menu-indicator{width:0}");
  bar = new DocumentTabs;
  bar->setObjectName("documents");
  bar->setFixedHeight(33);
  bar->setExpanding(false);
  bar->setUsesScrollButtons(true);
  bar->setDrawBase(false);
  tabrow->addWidget(bar);
  for (int i = 0; i < int(tabs.size()); i++) {
    auto &t = tabs[i];
    bar->addTab(t.caption +
                (t.saved != t.history.current.revision ? " *" : ""));
  }
  bar->setCurrentIndex(active);
  connect(bar, &QTabBar::currentChanged, this, [this](int i) {
    if (i >= 0 && i != active)
      switchTo(i);
  });
  connect(bar, &QTabBar::tabCloseRequested, this, &Editor::closeTab);
  button(tabrow, "plus", tr2("New project", "Yeni proje"),
         [this] { sizeDialog(true); });
  tabrow->addStretch();
  auto *top = row(strip(layout, 44, "toolbar"), 7);
  top->setContentsMargins(8, 3, 8, 3);
  toolName = button(top, "pen", "", [] {});
  toolName->setFixedSize(118, 29);
  toolName->setProperty("caption", true);
  divider(top);
  label(top, tr2("Size:", "Boyut:"));
  auto *size = field(top, 1, 64, canvas->brushSize, 72, " px");
  connect(size, &QSpinBox::valueChanged, root,
          [this](int n) { canvas->brushSize = n; });
  label(top, tr2("Opacity:", "Opaklık:"));
  alpha = field(top, 0, 255, qAlpha(canvas->color), 70);
  connect(alpha, &QSpinBox::valueChanged, root, [this](int n) {
    choose((canvas->color & 0xffffff) | (Pixel(n) << 24));
  });
  auto *ink = new QComboBox;
  ink->addItems({tr2("Simple Ink", "Düz boya"), tr2("Dither", "Tarama"),
                 tr2("Inverse", "Ters tarama")});
  ink->setCurrentIndex(canvas->dither);
  ink->setFixedHeight(29);
  top->addWidget(ink);
  connect(ink, &QComboBox::currentIndexChanged, root,
          [this](int n) { canvas->dither = n; });
  auto *perfect = new QCheckBox(tr2("Pixel-perfect", "Piksel hassasiyeti"));
  perfect->setChecked(canvas->perfect);
  top->addWidget(perfect);
  connect(perfect, &QCheckBox::toggled, root,
          [this](bool on) { canvas->perfect = on; });
  divider(top);
  auto *sym = button(
      top, "mirror", tr2("Mirror X", "Yatay simetri"),
      [this] { canvas->mirrorX = !canvas->mirrorX; }, "M");
  sym->setCheckable(true);
  sym->setChecked(canvas->mirrorX);
  auto *g = button(
      top, "grid", tr2("Pixel grid", "Piksel ızgarası"),
      [this] {
        canvas->grid = !canvas->grid;
        canvas->update();
      },
      "G");
  g->setCheckable(true);
  g->setChecked(canvas->grid);
  top->addStretch();
  previewToggle = button(top, "preview", tr2("Preview", "Önizleme"), [this] {
    preview->setVisible(!preview->isVisible());
  });
  previewToggle->setCheckable(true);
  previewToggle->setChecked(true);
  button(top, "layout", tr2("Palette", "Palet"),
         [this] { paletteDock->setVisible(!paletteDock->isVisible()); });
  button(top, "timeline", tr2("Timeline", "Zaman çizelgesi"),
         [this] { timeDock->setVisible(!timeDock->isVisible()); });
  button(top, "save", tr2("Save", "Kaydet"), [this] { store(); });
  split = new QSplitter(Qt::Vertical);
  split->setHandleWidth(4);
  split->setChildrenCollapsible(false);
  layout->addWidget(split, 1);
  auto *mid = new QWidget;
  auto *body = row(mid, 3);
  split->addWidget(mid);
  auto header = [](QVBoxLayout *box, QString name, QWidget *dock) {
    auto *h = row(strip(box, 30, "header"), 1);
    h->setContentsMargins(7, 0, 3, 0);
    label(h, name);
    h->addStretch();
    auto *hide = new QPushButton("×");
    hide->setFixedSize(24, 24);
    hide->setStyleSheet("font-size:20px");
    h->addWidget(hide);
    QObject::connect(hide, &QPushButton::clicked, dock, &QWidget::hide);
  };
  paletteDock = new QWidget;
  paletteDock->setFixedWidth(225);
  auto *pal = column(paletteDock);
  body->addWidget(paletteDock);
  header(pal, tr2("Palette", "Palet"), paletteDock);
  colors = new PalettePanel;
  pal->addWidget(colors, 1);
  colors->picked = [this](Pixel c) {
    choose((c & 0xffffff) |
           (Pixel(alpha->value() ? alpha->value() : 255) << 24));
  };
  body->addWidget(canvas, 1);
  canvas->show();
  preview = new PreviewPanel;
  preview->setParent(canvas);

  preview->togglePlay = [this] { togglePlay(); };
  preview->installEventFilter(this);
  canvas->installEventFilter(this);
  preview->show();
  placePreview();
  tools = new QWidget;
  tools->setFixedWidth(82);
  body->addWidget(tools);
  auto *rail = new QGridLayout(tools);
  rail->setContentsMargins(5, 7, 5, 5);
  rail->setSpacing(2);
  auto *group = new QButtonGroup(root);
  auto *toolList = new QMenu(toolName);
  toolName->setMenu(toolList);
  toolName->setStyleSheet("QPushButton::menu-indicator{width:0}");
  auto addTool = [&](int pos, QString art, QString text, Canvas::Tool tool,
                     QString key) {
    auto set = [this, art, text, tool] {
      canvas->finish();
      canvas->tool = tool;
      canvas->setCursor(tool == Canvas::Hand ? Qt::OpenHandCursor
                                             : Qt::CrossCursor);
      toolName->setText(" " + text);
      toolName->setIcon(icon(art));
    };
    auto *b = button(nullptr, art, text, set, key);
    b->setCheckable(true);
    group->addButton(b);
    b->setFixedSize(34, 33);
    b->setIconSize({23, 23});
    rail->addWidget(b, pos / 2, pos % 2);
    action(toolList, text, "", [b] { b->click(); });
    if (canvas->tool == tool) {
      b->setChecked(true);
      set();
    }
  };
  addTool(0, "select", tr2("Select", "Seçim"), Canvas::Select, "S");
  addTool(2, "pen", tr2("Pencil", "Kalem"), Canvas::Pen, "B");
  addTool(3, "bucket", tr2("Fill", "Dolgu"), Canvas::Bucket, "K");
  addTool(4, "erase", tr2("Eraser", "Silgi"), Canvas::Erase, "E");
  addTool(5, "pick", tr2("Picker", "Damlalık"), Canvas::Picker, "I");
  addTool(6, "line", tr2("Line", "Çizgi"), Canvas::Line, "L");
  addTool(8, "rect", tr2("Rectangle", "Dikdörtgen"), Canvas::Rect, "R");
  addTool(9, "ellipse", tr2("Ellipse", "Elips"), Canvas::Ellipse, "U");
  addTool(11, "hand", tr2("Hand", "Taşı"), Canvas::Hand, "H");
  auto railAction = [&](int pos, QString art, QString tip,
                        std::function<void()> fn) {
    auto *b = button(nullptr, art, tip, fn);
    b->setFixedSize(34, 33);
    b->setIconSize({22, 22});
    rail->addWidget(b, pos / 2, pos % 2);
    return b;
  };
  railAction(1, "flip", flipLabel, [this] { turn(0); });
  railAction(7, "rotate", rotateLabel, [this] { turn(1); });
  railAction(10, "move", tr2("Center and fit", "Ortala ve sığdır"),
             [this] { canvas->fit(); });
  railAction(12, "zoom", tr2("Zoom in", "Yakınlaştır"),
             [this] { canvas->scale(1, canvas->rect().center()); });
  railAction(13, "minus", tr2("Zoom out", "Uzaklaştır"),
             [this] { canvas->scale(-1, canvas->rect().center()); });
  rail->setRowStretch(7, 1);
  action(view, tr2("Show all panels", "Tüm panelleri göster"), "Tab", [this] {
    paletteDock->show();
    timeDock->show();
    preview->show();
  });
  auto *fillMode = action(view, tr2("Filled shapes", "Dolu şekiller"), "",
                          [this] { canvas->filled = !canvas->filled; });
  fillMode->setCheckable(true);
  fillMode->setChecked(canvas->filled);
  timeDock = new QWidget;
  auto *time = column(timeDock);
  split->addWidget(timeDock);
  header(time, tr2("Timeline", "Zaman çizelgesi"), timeDock);
  auto *tr = row(strip(time, 43, "toolbar"), 3);
  tr->setContentsMargins(5, 4, 6, 4);
  auto addLayer = [this] {
    if (!fits(d.w, d.h, d.frames.size(), d.layers.size() + 1)) {
      status->setText(tr2("Layer limit", "Katman sınırı"));
      return;
    }
    change([&] {
      d.addLayer();
      s.layer = d.layers.size() - 1;
      d.layers.back().name =
          (tr2("Layer ", "Katman ") + QString::number(s.layer + 1))
              .toStdString();
    });
  };
  auto removeLayer = [this] {
    if (rejectLocked() || d.layers.size() <= 1)
      return;
    change([&] {
      d.removeLayer(s.layer);
      s.layer = std::max(0, s.layer - 1);
    });
  };
  auto layerControl = [&](QString art, QString tip, std::function<void()> fn) {
    button(tr, art, tip, fn);
    action(layer, tip, "", fn);
  };
  layerControl("new", tr2("New layer", "Yeni katman"), addLayer);
  layerControl("dup", tr2("Duplicate layer", "Katmanı kopyala"), [this] {
    if (!fits(d.w, d.h, d.frames.size(), d.layers.size() + 1))
      return;
    change([&] {
      int i = s.layer;
      d.addLayer();
      auto id = d.layers.back().id;
      d.layers.back() = d.layers[i];
      d.layers.back().id = id;
      d.layers.back().name = QString::fromStdString(d.layers[i].name)
                                 .left(245)
                                 .append(tr2(" copy", " kopya"))
                                 .toStdString();
      for (auto &f : d.frames)
        f.cells.back() = f.cells[i];
      s.layer = d.layers.size() - 1;
    });
  });
  layerControl("del", tr2("Delete layer", "Katmanı sil"), removeLayer);
  divider(tr);
  for (int dir : {1, -1})
    layerControl(dir == 1 ? "up" : "down",
                 dir == 1 ? tr2("Raise layer", "Katmanı yükselt")
                          : tr2("Lower layer", "Katmanı indir"),
                 [this, dir] {
                   int j = s.layer + dir;
                   if (j >= 0 && j < int(d.layers.size()))
                     change([&] {
                       d.moveLayer(s.layer, j);
                       s.layer = j;
                     });
                 });
  divider(tr);
  auto go = [this](int n) {
    stop();
    int total = int(d.frames.size());
    showFrame((n + total) % total);
  };
  button(tr, "start", tr2("First frame", "İlk kare"), [go] { go(0); });
  button(
      tr, "prev", tr2("Previous frame", "Önceki kare"),
      [=, this] { go(s.frame - 1); }, ",");
  play = button(
      tr, "play", tr2("Play / pause", "Oynat / duraklat"),
      [this] { togglePlay(); }, "Space");
  play->setObjectName("play");
  play->setStyleSheet("background:#303e50;border:1px solid #468ddf");
  button(
      tr, "next", tr2("Next frame", "Sonraki kare"),
      [=, this] { go(s.frame + 1); }, ".");
  button(tr, "end", tr2("Last frame", "Son kare"), [go] { go(-1); });
  auto *repeat =
      button(tr, "loop", tr2("Loop", "Döngü"), [this] { loop = !loop; });
  repeat->setCheckable(true);
  repeat->setChecked(loop);
  divider(tr);
  duration = field(tr, 10, 60000, 120, 107, " ms");
  duration->setObjectName("duration");
  connect(duration, &QSpinBox::valueChanged, root, [this](int ms) {
    if (!updating)
      change([&] { d.frames[s.frame].ms = ms; });
  });
  auto *onion = button(
      tr, "onion", tr2("Onion skin", "Komşu kareler"),
      [this] {
        canvas->onion = !canvas->onion;
        canvas->refresh();
      },
      "O");
  onion->setCheckable(true);
  onion->setChecked(canvas->onion);
  button(tr, "tag", tr2("Frame tag", "Kare etiketi"), [this] { tag(); });
  divider(tr);
  for (bool copy : {false, true}) {
    auto text = copy ? tr2("Duplicate frame", "Kareyi kopyala")
                     : tr2("New frame", "Yeni kare");
    auto fn = [this, copy] {
      if (!fits(d.w, d.h, d.frames.size() + 1, d.layers.size())) {
        status->setText(tr2("Frame limit", "Kare sınırı"));
        return;
      }
      change([&] {
        d.addFrame(s.frame, copy);
        ++s.frame;
      });
    };
    button(tr, copy ? "dup" : "plus", text, fn, copy ? "Ctrl+D" : "Alt+N");
    action(frame, text, "", fn);
  }
  auto removeFrame = [this] {
    if (d.frames.size() > 1)
      change([&] {
        d.frames.erase(d.frames.begin() + s.frame);
        s.frame = std::min(s.frame, int(d.frames.size()) - 1);
      });
  };
  button(tr, "del", tr2("Delete frame", "Kareyi sil"), removeFrame);
  action(frame, tr2("Delete frame", "Kareyi sil"), "", removeFrame);
  action(frame, tr2("Frame tag…", "Kare etiketi…"), "", [this] { tag(); });
  action(frame, tr2("Play / pause", "Oynat / duraklat"), "",
         [this] { togglePlay(); });
  tr->addStretch();
  frames = new Timeline(s);
  time->addWidget(frames, 1);
  auto *scale = new QSlider(Qt::Horizontal);
  scale->setRange(24, 180);
  scale->setValue(92);
  scale->setFixedWidth(110);
  button(tr, "minus", tr2("Narrow cells", "Hücreleri daralt"),
         [scale] { scale->setValue(scale->value() - 12); });
  tr->addWidget(scale);
  button(tr, "magnify", tr2("Widen cells", "Hücreleri genişlet"),
         [scale] { scale->setValue(scale->value() + 12); });
  connect(scale, &QSlider::valueChanged, frames, &Timeline::setCellWidth);
  frames->select = [this](int i, int l) {
    stop();
    s.layer = l;
    showFrame(i);
  };
  frames->toggleVisibility = [this](int l) {
    change([&] { d.layers[l].visible = !d.layers[l].visible; });
  };
  frames->toggleLock = [this](int l) {
    change([&] { d.layers[l].locked = !d.layers[l].locked; });
  };
  frames->renameLayer = [this](int l, QString name) {
    change([&] { d.layers[l].name = name.left(256).toStdString(); });
  };
  frames->opacityChanged = [this](int l, int a) {
    change([&] { d.layers[l].opacity = a; });
  };
  split->setSizes({370, 310});
  auto *footer = row(strip(layout, 30, "footer"), 12);
  footer->setContentsMargins(9, 0, 10, 0);
  status = label(footer, "");
  status->setMinimumWidth(0);
  status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  footer->setStretch(0, 1);
  divider(footer);
  coords = label(footer, "X: --   Y: --");
  divider(footer);
  dimensions = label(footer, "");
  divider(footer);
  counter = label(footer, "");
  divider(footer);
  colorLabel = label(footer, "");
  divider(footer);
  zoomLabel = label(footer, "");
  canvas->scaled = [this] {
    zoomLabel->setText(QString("%1%").arg(canvas->zoom * 100));
  };
  canvas->info = [this](QString text) {
    if (!text.startsWith("X:"))
      status->setText(text);
  };
  canvas->hovered = [this](Point p, Pixel) {
    coords->setText(p.x < 0 ? "X: --  Y: --"
                            : QString("X: %1  Y: %2").arg(p.x).arg(p.y));
  };
  canvas->picked = [this] { choose(canvas->color); };
  canvas->begin = [this] { history.checkpoint(); };
  canvas->changed = [this] {
    if (canvas->tool == Canvas::Bucket)
      canvas->refresh();
    updateTitle();
    frames->refresh();
    preview->refresh(d, s.frame, false);
  };
  canvas->selectionChanged = [this] {
    status->setText(tr2("Selection", "Seçim") +
                    QString("  %1 × %2")
                        .arg(canvas->selection.width())
                        .arg(canvas->selection.height()));
  };
  choose(canvas->color);
}
void Editor::placePreview() {
  if (!canvas || !preview)
    return;
  const int maxX = std::max(0, canvas->width() - preview->width());
  const int maxY = std::max(0, canvas->height() - preview->height());
  const QPoint target =
      previewMoved ? previewPos
                   : QPoint(std::max(20, maxX - 23), std::max(20, maxY - 15));
  preview->move(std::clamp(target.x(), 0, maxX),
                std::clamp(target.y(), 0, maxY));
}
bool Editor::eventFilter(QObject *obj, QEvent *e) {
  if (obj == preview) {
    if (e->type() == QEvent::MouseButtonPress) {
      auto *m = static_cast<QMouseEvent *>(e);
      if (m->button() == Qt::LeftButton && m->pos().y() < 31) {
        draggingPreview = true;
        previewOffset = m->pos();
        return true;
      }
    }
    if (e->type() == QEvent::MouseMove && draggingPreview) {
      auto pos =
          canvas->mapFromGlobal(
              static_cast<QMouseEvent *>(e)->globalPosition().toPoint()) -
          previewOffset;
      const QPoint clamped(
          std::clamp(pos.x(), 0,
                     std::max(0, canvas->width() - preview->width())),
          std::clamp(pos.y(), 0,
                     std::max(0, canvas->height() - preview->height())));
      if (clamped != preview->pos()) {
        previewPos = clamped;
        previewMoved = true;
        preview->move(clamped);
      }
      return true;
    }
    if (e->type() == QEvent::MouseButtonRelease || e->type() == QEvent::Hide)
      draggingPreview = false;
  }
  if (obj == preview &&
      (e->type() == QEvent::Hide || e->type() == QEvent::Show))
    previewToggle->setChecked(e->type() == QEvent::Show);
  if ((obj == canvas || obj == preview) && e->type() == QEvent::Resize &&
      preview)
    placePreview();
  return QMainWindow::eventFilter(obj, e);
}
void Editor::choose(Pixel c) {
  canvas->color = c;
  colors->setColor(c);
  QSignalBlocker blocker(alpha);
  alpha->setValue(qAlpha(c));
  colorLabel->setText(QColor::fromRgba(c).name().toUpper());
}
void Editor::updateTitle() {
  QString text = caption;
  if (!file.isEmpty())
    text = QFileInfo(file).fileName();
  if (saved != s.revision)
    text += " *";
  bar->setTabText(active, text);
  bar->setTabToolTip(active, file);
  setWindowTitle(text + " — Sprixion");
}
void Editor::refresh() {
  updateTitle();
  dimensions->setText(QString("%1×%2").arg(d.w).arg(d.h));
  if (canvas->selection.isEmpty())
    status->setText(
        tr2("Right-click: pick color     •     Middle button: pan    "
            " •     Wheel: zoom",
            "Sağ tık: renk al     •     Orta tuş: taşı     •     "
            "Tekerlek: yakınlaştır"));
  else
    canvas->selectionChanged();
  showFrame(s.frame);
  canvas->scaled();
}
void Editor::showFrame(int i) {
  QScopedValueRollback<bool> guard(updating, true);
  s.frame = i;
  frames->refresh();
  duration->setValue(d.frames[i].ms);
  duration->setToolTip(QString::number(1000. / d.frames[i].ms, 'f', 1) +
                       " fps");
  counter->setText(tr2("Frame ", "Kare ") +
                   QString("%1/%2").arg(i + 1).arg(d.frames.size()));
  canvas->refresh();
  preview->refresh(d, s.frame, canvas->playing);
}
void Editor::playFrame(int i) {
  const qint64 frameMs = d.frames[i].ms;
  playbackDeadline += frameMs;
  showFrame(i);
  const qint64 now = playbackNow();
  // Rebase after a long stall so the new frame gets a full display interval.
  if (now - playbackDeadline >= frameMs)
    playbackDeadline = now + frameMs;
  timer.start(int(std::max<qint64>(1, playbackDeadline - now)));
}
void Editor::togglePlay() {
  if (canvas->playing) {
    stop();
    return;
  }
  canvas->finish();
  canvas->playing = true;
  play->setIcon(icon("pause"));
  playbackDeadline = playbackNow();
  playFrame(s.frame);
}
void Editor::stop() {
  canvas->finish();
  timer.stop();
  if (canvas->playing) {
    canvas->playing = false;
    play->setIcon(icon("play"));
    canvas->refresh();
    preview->refresh(d, s.frame, false);
  }
}
void Editor::change(std::function<void()> fn) {
  stop();
  history.checkpoint();
  fn();
  refresh();
}
bool Editor::rejectLocked() {
  if (!d.layers[s.layer].locked)
    return false;
  status->setText(tr2("Locked layer", "Katman kilitli"));
  return true;
}
void Editor::turn(int reverse) {
  if (rejectLocked())
    return;
  change([&] {
    auto source = s.cel();
    for (int y = 0; y < d.h; y++)
      for (int x = 0; x < d.w; x++)
        s.cel().set(x, y, source.get(d.w - x - 1, reverse ? d.h - y - 1 : y));
  });
}
void Editor::clearSelection() {
  if (canvas->selection.isEmpty() || rejectLocked())
    return;
  auto r = canvas->selection.intersected({0, 0, d.w, d.h});
  change([&] {
    for (int y = r.top(); y <= r.bottom(); ++y)
      for (int x = r.left(); x <= r.right(); ++x)
        s.cel().set(x, y, 0);
  });
}
void Editor::tag() {
  stop();
  bool ok;
  auto value = QInputDialog::getText(
      this, tr2("Frame tag", "Kare etiketi"), tr2("Name", "Ad"),
      QLineEdit::Normal, QString::fromStdString(d.frames[s.frame].tag), &ok);
  if (ok)
    change([&] { d.frames[s.frame].tag = value.left(80).toStdString(); });
}
void Editor::reset(Document doc, QString name, QString path) {
  stop();
  history = History{};
  d = std::move(doc);
  if (name.isEmpty()) {
    name = tr2("Untitled", "Adsız");
    d.layers[0].name = tr2("Layer 1", "Katman 1").toStdString();
  }
  file = path;
  caption = name;
  saved = 0;
  ++viewToken;
  canvas->selection = {};
  canvas->fit();
  view = canvas->view();
  const uint64_t token = viewToken;
  const Canvas::View initial = view;
  const uint64_t serial = canvas->viewSerial();
  refresh();
  QTimer::singleShot(0, this, [this, token, initial, serial] {
    if (token != viewToken || canvas->busy() ||
        canvas->viewSerial() != serial || canvas->view() != initial)
      return;
    canvas->fit();
  });
}
void Editor::newTab(Document doc, QString name, QString path) {
  stop();
  if (!file.isEmpty() || s.revision || history.can(true) || !s.cel().empty() ||
      name.isEmpty() || d.w != 32 || d.h != 32 || d.frames.size() > 1 ||
      d.layers.size() > 1) {
    view = canvas->view();
    tabs[active] = std::move(static_cast<Project &>(*this));
    tabs.emplace_back();
    active = tabs.size() - 1;
    QSignalBlocker guard(bar);
    bar->addTab(name);
    bar->setCurrentIndex(active);
  }
  reset(std::move(doc), name, path);
}
void Editor::example() {
  newTab(knight(), "hero_knight.sprixion", {});
  s.layer = 4;
  s.frame = 3;

  refresh();
}
void Editor::switchTo(int index) {
  if (index == active)
    return;
  stop();
  view = canvas->view();
  tabs[active] = std::move(static_cast<Project &>(*this));
  active = index;
  static_cast<Project &>(*this) = std::move(tabs[index]);
  ++viewToken;
  QSignalBlocker guard(bar);
  bar->setCurrentIndex(index);
  canvas->setView(view);
  refresh();
}
void Editor::closeTab(int index) {
  if (index < 0 || index >= int(tabs.size()))
    return;
  switchTo(index);
  if (!confirm())
    return;
  if (tabs.size() == 1) {
    reset(Document());
    return;
  }
  QSignalBlocker guard(bar);
  tabs.erase(tabs.begin() + index);
  bar->removeTab(index);
  active = std::min(index, int(tabs.size()) - 1);
  static_cast<Project &>(*this) = std::move(tabs[active]);
  ++viewToken;
  bar->setCurrentIndex(active);
  canvas->setView(view);
  refresh();
}
void Editor::closeEvent(QCloseEvent *e) {
  const int original = active;
  if (!confirm()) {
    e->ignore();
    return;
  }
  for (int i = 0; i < int(tabs.size()); i++)
    if (i != original && tabs[i].saved != tabs[i].history.current.revision) {
      switchTo(i);
      if (!confirm()) {
        e->ignore();
        return;
      }
    }
  e->accept();
}
bool Editor::confirm() {
  stop();
  if (saved == s.revision)
    return true;
  QMessageBox box(QMessageBox::Question, "Sprixion",
                  caption + " — " +
                      tr2("Save changes?", "Değişiklikler kaydedilsin mi?"),
                  QMessageBox::NoButton, this);
  auto *yes = box.addButton(tr2("Save", "Kaydet"), QMessageBox::AcceptRole);
  auto *no = box.addButton(tr2("Discard", "Kaydetmeden kapat"),
                           QMessageBox::DestructiveRole);
  box.addButton(tr2("Cancel", "İptal"), QMessageBox::RejectRole);
  box.setDefaultButton(yes);
  box.exec();
  return box.clickedButton() == no || (box.clickedButton() == yes && store());
}
void Editor::notifyError(const std::exception &e) {
  QMessageBox::warning(this, tr2("Action failed", "İşlem tamamlanamadı"),
                       QString::fromUtf8(e.what()));
}
static QString pickDestination(QWidget *parent, QString name, QString ext,
                               QString filter, bool sheet = false) {
  auto path = QFileDialog::getSaveFileName(parent, tr2("Save", "Kaydet"),
                                           name + ext, filter, nullptr,
                                           QFileDialog::DontConfirmOverwrite);
  if (path.isEmpty())
    return {};
  if (!path.endsWith(ext, Qt::CaseInsensitive))
    path += ext;
  QStringList targets{path};
  if (sheet) {
    QFileInfo fi(path);
    targets << fi.dir().filePath(fi.completeBaseName() + ".json");
  }
  for (auto &p : targets) {
    if (QFileInfo::exists(p) &&
        QMessageBox::question(parent,
                              tr2("File already exists", "Dosya zaten var"),
                              QFileInfo(p).fileName() +
                                  tr2(" — overwrite?", " üzerine yazılsın mı?"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes)
      return {};
  }
  return path;
}
bool Editor::store(bool as) {
  stop();
  auto path = file;
  if (as || path.isEmpty())
    path = pickDestination(
        this, caption.endsWith(".sprixion") ? caption.chopped(9) : caption,
        ".sprixion", "Sprixion (*.sprixion)");
  if (path.isEmpty())
    return false;
  for (int i = 0; i < bar->count(); ++i)
    if (i != active && !tabs[i].file.isEmpty() &&
        QFileInfo(tabs[i].file) == QFileInfo(path)) {
      QMessageBox::warning(
          this, "Sprixion",
          tr2("Already open in another tab.", "Başka bir sekmede zaten açık."));
      return false;
    }
  try {
    save(d, path);
  } catch (const std::exception &e) {
    notifyError(e);
    return false;
  }
  saved = s.revision;
  file = path;
  caption = QFileInfo(file).completeBaseName();
  updateTitle();
  status->setText(tr2("Project saved", "Proje kaydedildi"));
  return true;
}
void Editor::open() {
  stop();
  auto path = QFileDialog::getOpenFileName(
      this, tr2("Open", "Aç"), {},
      tr2("Sprixion and PNG (*.sprixion *.png *.PNG)",
          "Sprixion ve PNG (*.sprixion *.png *.PNG)"));
  if (path.isEmpty())
    return;
  for (int i = 0; i < bar->count(); ++i) {
    const auto &existing = i == active ? file : tabs[i].file;
    if (!existing.isEmpty() && QFileInfo(existing) == QFileInfo(path)) {
      switchTo(i);
      return;
    }
  }
  try {
    bool png = path.endsWith(".png", Qt::CaseInsensitive);
    newTab(png ? importPng(path) : load(path),
           QFileInfo(path).completeBaseName(), png ? QString() : path);
  } catch (const std::exception &e) {
    notifyError(e);
  }
}
void Editor::output(bool sheet) {
  stop();
  auto path = pickDestination(
      this,
      (caption.endsWith(".sprixion") ? caption.chopped(9) : caption) +
          (sheet ? "-atlas" : tr2("-frame", "-kare")),
      ".png", "PNG (*.png)", sheet);
  if (path.isEmpty())
    return;
  try {
    if (sheet)
      exportSheet(d, path);
    else
      writePng(spr::render(d, s.frame), path);
    status->setText(
        sheet ? tr2("PNG and JSON exported", "PNG ve JSON oluşturuldu")
              : tr2("PNG frame saved", "Kare PNG olarak kaydedildi"));
  } catch (const std::exception &e) {
    notifyError(e);
  }
}
void Editor::sizeDialog(bool create) {
  stop();
  QDialog box(this);
  box.setWindowTitle(create ? tr2("New project", "Yeni proje")
                            : tr2("Canvas size", "Tuval boyutu"));
  auto *form = new QFormLayout(&box);
  auto field = [&](QString label, int value) {
    auto *spin = new StepBox;
    spin->setRange(1, limit);
    spin->setValue(value);
    spin->setSuffix(" px");
    form->addRow(label, spin);
    return spin;
  };
  auto *w = field(tr2("Width", "Genişlik"), create ? 32 : d.w);
  auto *h = field(tr2("Height", "Yükseklik"), create ? 32 : d.h);
  if (!create)
    form->addRow(new QLabel(
        tr2("Top left stays fixed. Shrinking crops overflowing pixels.",
            "Sol üst köşe sabit kalır. Küçültme işlemi\ntaşan pikselleri "
            "kırpar.")));
  auto *b =
      new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  b->button(QDialogButtonBox::Ok)
      ->setText(create ? tr2("Create", "Oluştur") : tr2("Apply", "Uygula"));
  b->button(QDialogButtonBox::Cancel)->setText(tr2("Cancel", "İptal"));
  form->addRow(b);
  connect(b, &QDialogButtonBox::accepted, &box, &QDialog::accept);
  connect(b, &QDialogButtonBox::rejected, &box, &QDialog::reject);
  if (!box.exec())
    return;
  if (create) {
    newTab(Document(w->value(), h->value()), {});
    return;
  }
  if (!fits(w->value(), h->value(), d.frames.size(), d.layers.size())) {
    QMessageBox::warning(
        this, tr2("Canvas size", "Tuval boyutu"),
        tr2("Too large for this layer and frame count.",
            "Bu boyut, katman ve kare sayısı için çok büyük."));
    return;
  }
  ++viewToken;
  change([&] {
    d.resize(w->value(), h->value());
    canvas->clampView();
  });
}
} // namespace spr
