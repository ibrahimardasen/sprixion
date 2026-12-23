#include "files.h"
#include <QElapsedTimer>
#include <QPainter>
#include <cstdio>
using namespace spr;
int main() {
  Document d(256, 256);
  for (int i = 1; i < 8; i++)
    d.addLayer();
  for (int i = 0; i < 24; i++) {
    if (i)
      d.addFrame(i - 1, false);
    for (int l = 0; l < 8; ++l) {
      auto &cel = d.frames[i].cells[l];
      for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x)
          if (((x + i * 4) / 32 + y / 32 + l) % 3 == 0)
            cel.set(x, y, 0x90c68032u + unsigned(l) * 0x050305);
    }
  }
  QImage canvas(1024, 1024, QImage::Format_ARGB32_Premultiplied);
  std::vector<double> samples;
  QElapsedTimer t;
  for (int i = 0; i < 125; i++) {
    t.start();
    auto frame = render(d, i % 24);
    canvas.fill(0xff272731);
    QPainter paint(&canvas);
    paint.drawImage(canvas.rect(), frame);
    paint.end();
    if (i >= 5)
      samples.push_back(t.nsecsElapsed() / 1e6);
  }
  std::sort(samples.begin(), samples.end());
  printf("CPU composite + QImage draw (256x256, 8 layers, 24 frames, 4x, 120 "
         "samples): median %.2f ms, p95 %.2f ms\n",
         samples[59], samples[113]);
}
