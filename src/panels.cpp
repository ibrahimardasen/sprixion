#include "panels.h"
#include "language.h"
namespace spr {
PalettePanel::PalettePanel() {
  setObjectName("spPalette");
  setMinimumSize(185, 275);
  setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
  setStyleSheet(R"(
 QWidget#spPalette QLineEdit,QWidget#spPalette QSpinBox {
 background:#202020;color:#e5e5e5;font-size:14px;border:1px solid #4b4b4b;
 border-radius:5px;padding:0;margin:0;min-width:0;min-height:0}
 QWidget#spPalette QLineEdit:focus,QWidget#spPalette QSpinBox:focus{border-color:#4e9fee}
 )");
  const QString codes =
      "ffffff e2e2e2 b9b9b9 8c8c8c 5e5e5e 343434 000000 583821 8c5c35 "
      "946132 562334 c72a2a f3701c fc9c14 ffc833 ffeb66 d9d949 4f9a48 51ab59 "
      "97ba40 52943a 327e58 59bf91 a4dcd7 89d1df 5394c9 3c80b8 365f9d 242956 "
      "3098bd 36558f 304576 361e59 80276d a43c7b e95786 f76c82 f3af93 f8c89a "
      "f6d09f dca975 bd875d 976144 88533e 603b34";
  for (const auto &s : codes.split(' '))
    entries << QColor("#" + s);
  hex = new QLineEdit(this);
  hex->setAlignment(Qt::AlignCenter);
  hex->setMaxLength(7);
  hex->setValidator(new QRegularExpressionValidator(
      QRegularExpression("#?[0-9a-fA-F]{0,6}"), hex));
  connect(hex, &QLineEdit::editingFinished, this, [this] {
    auto t = hex->text().trimmed();
    QColor c(t.startsWith('#') ? t : "#" + t);
    if (c.isValid()) {
      c.setAlpha(current.alpha());
      select(c);
    } else
      sync();
  });
  for (int i = 0; i < 3; i++) {
    auto *b = hsv[i] = new QSpinBox(this);
    b->setRange(0, i ? 100 : 359);
    b->setButtonSymbols(QAbstractSpinBox::NoButtons);
    b->setAlignment(Qt::AlignCenter);
    b->setKeyboardTracking(false);
    b->setToolTip(i == 0   ? tr2("Hue (degrees)", "Ton (derece)")
                  : i == 1 ? tr2("Saturation (%)", "Doygunluk (%)")
                           : tr2("Value (%)", "Parlaklık (%)"));
    connect(b, &QSpinBox::valueChanged, this, [this, i](int n) {
      if (i == 0)
        hue = n;
      select(QColor::fromHsv(
          hue, i == 1 ? qRound(n * 2.55) : current.hsvSaturation(),
          i == 2 ? qRound(n * 2.55) : current.value(), current.alpha()));
    });
  }
  setToolTip(tr2("Click a color to draw. Right-click for background. Click the "
                 "pencil to edit.",
                 "Çizim için renk seçin. Arka renk için sağ tıklayın. "
                 "Düzenlemek için kaleme tıklayın."));
  sync();
}
QRect PalettePanel::square() const {
  int side = std::min(width() - 112, (height() - 82) * 46 / 100);
  return {9, height() - side - 9, side, side};
}
QRect PalettePanel::hueBar() const {
  const QRect s = square();
  return {s.right() + 11, s.y(), 16, s.height()};
}
QRect PalettePanel::chips() const {
  return {8, 8, width() - 16, square().top() - 81};
}
void PalettePanel::resizeEvent(QResizeEvent *) {
  auto s = square();
  hex->setGeometry(72, s.top() - 38, width() - 81, 29);
  int left = hueBar().right() + 30;
  for (int i = 0; i < 3; i++)
    hsv[i]->setGeometry(left, s.top() + 4 + i * (s.height() - 36) / 2,
                        width() - left - 9, 28);
}
void PalettePanel::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.fillRect(rect(), QColor("#272727"));
  p.setPen(QColor("#505050"));
  p.setBrush(QColor("#252525"));
  p.setRenderHint(QPainter::Antialiasing);
  p.drawRoundedRect(chips(), 5, 5);
  auto box = chips().adjusted(3, 3, -3, -3);
  int cw = box.width() / 10, ch = std::min(cw, box.height() / 5);
  p.setPen(QPen(QColor("#d3d3d3"), 1.5));
  p.save();
  const int centerX = box.x() + cw / 2;
  const int centerY = box.y() + ch / 2;
  p.translate(centerX, centerY);
  p.rotate(42);
  p.drawRect(QRectF(-1.7, -6, 3.4, 10));
  p.drawLine(QPointF(-1.7, -3), QPointF(1.7, -3));
  p.drawLine(QPointF(0, 5), QPointF(0, 7));
  p.restore();
  p.setRenderHint(QPainter::Antialiasing, false);
  for (int i = 1; i <= entries.size(); i++) {
    QRect cell(box.x() + (i % 10) * cw, box.y() + (i / 10) * ch, cw - 1,
               ch - 1);
    p.fillRect(cell, entries[i - 1]);
    if (i - 1 == selected) {
      p.setPen(Qt::white);
      p.drawRect(cell.adjusted(0, 0, -1, -1));
      p.setPen(Qt::black);
      p.drawRect(cell.adjusted(1, 1, -2, -2));
    }
  }
  auto s = square(), h = hueBar();
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(QColor("#5c5c5c"));
  p.setBrush(secondary);
  p.drawRoundedRect(QRect(28, s.y() - 43, 33, 33), 5, 5);
  p.setBrush(current);
  p.drawRoundedRect(QRect(9, s.y() - 62, 33, 33), 5, 5);
  QLinearGradient sat(s.left(), 0, s.right(), 0);
  sat.setColorAt(0, Qt::white);
  sat.setColorAt(1, QColor::fromHsv(hue, 255, 255));
  QLinearGradient val(0, s.top(), 0, s.bottom());
  val.setColorAt(0, Qt::transparent);
  val.setColorAt(1, Qt::black);
  p.setPen(Qt::NoPen);
  p.setBrush(sat);
  p.drawRoundedRect(s, 4, 4);
  p.setBrush(val);
  p.drawRoundedRect(s, 4, 4);
  QLinearGradient rainbow(0, h.top(), 0, h.bottom());
  for (int n = 0; n <= 6; n++)
    rainbow.setColorAt(n / 6., QColor::fromHsv((360 - n * 60) % 360, 255, 255));
  p.setBrush(rainbow);
  p.drawRoundedRect(h, 3, 3);
  p.setBrush(Qt::NoBrush);
  p.setPen(QColor("#515151"));
  p.drawRoundedRect(s, 4, 4);
  p.drawRoundedRect(h, 3, 3);
  QPoint focus(s.x() + qRound(current.hsvSaturationF() * (s.width() - 1)),
               s.y() + qRound((1 - current.valueF()) * (s.height() - 1)));
  p.setPen(QPen(Qt::black, 1.5));
  p.drawEllipse(focus, 4, 4);
  p.setPen(QPen(Qt::white, 1));
  p.drawEllipse(focus, 3, 3);
  p.setPen(Qt::black);
  p.setBrush(Qt::white);
  p.drawRect(h.x(), h.top() + qRound((359 - hue) * (h.height() - 1) / 359.) - 1,
             h.width(), 3);
  QFont f = font();
  f.setPixelSize(15);
  p.setFont(f);
  p.setPen(QColor("#dddddd"));
  for (int i = 0; i < 3; i++)
    p.drawText(QRect(h.right() + 2, hsv[i]->y(), 29, 28), Qt::AlignCenter,
               QString("HSV").mid(i, 1));
}
void PalettePanel::sync() {
  hex->setText(current.name().toUpper());
  int values[] = {hue, qRound(current.hsvSaturationF() * 100),
                  qRound(current.valueF() * 100)};
  for (int i = 0; i < 3; i++) {
    QSignalBlocker b(hsv[i]);
    hsv[i]->setValue(values[i]);
  }
  update();
}
void PalettePanel::setColor(Pixel p) {
  current = QColor::fromRgba(p);
  if (current.hsvHue() >= 0)
    hue = current.hsvHue();
  selected = entries.indexOf(current);
  sync();
}
void PalettePanel::select(QColor color) {
  setColor(color.rgba());
  if (picked)
    picked(current.rgba());
}
void PalettePanel::editColor(bool back) {
  auto c = QColorDialog::getColor(back ? secondary : current, this,
                                  tr2("Color", "Renk"));
  if (!c.isValid())
    return;
  if (back) {
    secondary = c;
    update();
  } else
    select(c);
}
void PalettePanel::mousePressEvent(QMouseEvent *e) {
  const QPoint pos = e->pos();
  drag = Drag::None;
  if (chips().contains(pos)) {
    auto box = chips().adjusted(3, 3, -3, -3);
    int cw = box.width() / 10, ch = std::min(cw, box.height() / 5);
    int x = pos.x() - box.x(), y = pos.y() - box.y();
    if (x < 0 || y < 0 || x >= cw * 10 || y >= ch * 5)
      return;
    int i = y / ch * 10 + x / cw - 1;
    if (i < 0) {
      if (selected < 0) {
        editColor(false);
        return;
      }
      int old = selected;
      auto c = QColorDialog::getColor(
          current, this, tr2("Edit swatch", "Palet rengini değiştir"));
      if (c.isValid()) {
        entries[old] = c;
        select(c);
      }
      return;
    }
    if (i < entries.size()) {
      if (e->button() == Qt::RightButton) {
        secondary = entries[i];
        update();
      } else
        select(entries[i]);
    }
    return;
  }
  if (square().contains(pos))
    drag = Drag::SV;
  else if (hueBar().contains(pos))
    drag = Drag::Hue;
  else if (QRect(9, square().y() - 62, 33, 33).contains(pos)) {
    editColor(false);
    return;
  } else if (QRect(28, square().y() - 43, 33, 33).contains(pos)) {
    if (e->button() == Qt::RightButton)
      editColor(true);
    else {
      std::swap(current, secondary);
      select(current);
    }
    return;
  }
  mouseMoveEvent(e);
}
void PalettePanel::mouseMoveEvent(QMouseEvent *e) {
  if (!e->buttons())
    return;
  auto s = square();
  int u = std::clamp(e->pos().x() - s.x(), 0, s.width() - 1);
  int v = std::clamp(e->pos().y() - s.y(), 0, s.height() - 1);
  if (drag == Drag::Hue) {
    hue = 359 - v * 359 / (s.height() - 1);
    select(QColor::fromHsv(hue, current.hsvSaturation(), current.value(),
                           current.alpha()));
  }
  if (drag == Drag::SV)
    select(QColor::fromHsv(hue, u * 255 / (s.width() - 1),
                           255 - v * 255 / (s.height() - 1), current.alpha()));
}
PreviewPanel::PreviewPanel() {
  setObjectName("spPreview");
  setFixedSize(154, 165);
  setStyleSheet(R"(
 QWidget#spPreview QLabel{background:transparent;border:none;padding:0;color:#e0e0e0;font-size:15px}
 QWidget#spPreview QPushButton{background:transparent;border:none;color:#d6d6d6;font-size:18px;padding:0;margin:0;min-width:0;min-height:0}
 QWidget#spPreview QPushButton#spPlay{background:#3c3c3c;border:1px solid #595959;border-radius:5px;font-size:17px}
 QWidget#spPreview QPushButton:hover,QWidget#spPreview QPushButton#spPlay:hover{background:#505050}
 )");
  auto *title = new QLabel(tr2("Preview", "Önizleme"), this);
  title->setGeometry(9, 0, 88, 31);
  title->setAttribute(Qt::WA_TransparentForMouseEvents);
  auto *expand = new QPushButton("□", this);
  expand->setGeometry(98, 4, 24, 23);
  expand->setFocusPolicy(Qt::NoFocus);
  expand->setToolTip(tr2("Fit preview", "Önizlemeyi sığdır"));
  connect(expand, &QPushButton::clicked, this, [this] {
    expanded = !expanded;
    update();
  });
  auto *close = new QPushButton("×", this);
  close->setGeometry(125, 4, 24, 23);
  close->setFocusPolicy(Qt::NoFocus);
  close->setToolTip(tr2("Hide preview", "Önizlemeyi gizle"));
  connect(close, &QPushButton::clicked, this, &QWidget::hide);
  play = new QPushButton("▶", this);
  play->setObjectName("spPlay");
  play->setGeometry(9, 129, 29, 28);
  play->setFocusPolicy(Qt::NoFocus);
  connect(play, &QPushButton::clicked, this, [this] {
    if (togglePlay)
      togglePlay();
  });
  counter = new QLabel(this);
  counter->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  counter->setGeometry(42, 129, 101, 28);
}
void PreviewPanel::refresh(const Document &d, int frame, bool playing) {
  if (frame < 0 || frame >= int(d.frames.size()))
    return;
  image = spr::render(d, frame);
  counter->setText(QString("%1/%2").arg(frame + 1).arg(d.frames.size()));
  play->setText(playing ? "Ⅱ" : "▶");
  play->setToolTip(playing ? tr2("Pause", "Duraklat") : tr2("Play", "Oynat"));
  update();
}
void PreviewPanel::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(QColor("#535353"));
  p.setBrush(QColor("#272727"));
  p.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 9, 9);
  p.setPen(Qt::NoPen);
  p.setBrush(QColor("#373737"));
  p.drawRoundedRect(rect().adjusted(1, 1, -2, -136), 8, 8);
  p.fillRect(1, 13, width() - 2, 17, QColor("#373737"));
  p.setPen(QColor("#484848"));
  p.drawLine(1, 30, width() - 2, 30);
  p.setRenderHint(QPainter::Antialiasing, false);
  if (image.isNull())
    return;
  QSize size = image.size().scaled(expanded ? QSize(144, 94) : QSize(82, 82),
                                   Qt::KeepAspectRatio);
  size = size.expandedTo(QSize(1, 1));
  QRect box(QPoint(), size);
  box.moveCenter({76, 80});
  QPixmap checker(20, 20);
  checker.fill(QColor("#767676"));
  QPainter t(&checker);
  t.fillRect(0, 0, 10, 10, QColor("#959595"));
  t.fillRect(10, 10, 10, 10, QColor("#959595"));
  t.end();
  p.setBrushOrigin(box.topLeft());
  p.fillRect(box, QBrush(checker));
  p.setRenderHint(QPainter::SmoothPixmapTransform, false);
  p.drawImage(box, image);
  p.setPen(Qt::black);
  p.setBrush(Qt::NoBrush);
  p.drawRect(box.adjusted(-1, -1, 0, 0));
}
} // namespace spr
