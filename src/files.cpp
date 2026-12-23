#include "files.h"
#include "language.h"
#include <QImageReader>
#include <QtCore>
#include <archive.h>
#include <archive_entry.h>
#include <cstring>
#include <set>
#include <stdexcept>
namespace spr {
using Json = QJsonObject;
using Array = QJsonArray;
static void require(bool ok,
                    QString message = tr2("Invalid or incomplete project",
                                          "Geçersiz veya eksik proje verisi")) {
  if (!ok)
    throw std::runtime_error(message.toStdString());
}
bool fits(int w, int h, int f, int l) {
  return w > 0 && h > 0 && w <= limit && h <= limit && f >= 1 && f <= 512 &&
         l >= 1 && l <= 128 &&
         qint64((w + 31) / 32) * ((h + 31) / 32) * l * f <= 65536;
}
QImage render(const Document &d, int i) {
  QImage img(d.w, d.h, QImage::Format_ARGB32);
  require(!img.isNull(),
          tr2("Could not create image", "Görüntü oluşturulamadı"));
  for (int y = 0; y < d.h; y++) {
    auto row = reinterpret_cast<QRgb *>(img.scanLine(y));
    for (int x = 0; x < d.w; x++)
      row[x] = d.composite(i, x, y);
  }
  return img;
}
static QByteArray png(const QImage &i) {
  QByteArray bytes;
  QBuffer buffer(&bytes);
  buffer.open(QIODevice::WriteOnly);
  require(i.save(&buffer, "PNG"),
          tr2("PNG encoding failed", "PNG kodlanamadı"));
  return bytes;
}
static void write(const QString &path, const QByteArray &data) {
  QSaveFile f(path);
  require(f.open(QIODevice::WriteOnly) && f.write(data) == data.size() &&
              f.commit(),
          tr2("Could not write: ", "Yazılamadı: ") + path);
}
void writePng(const QImage &i, const QString &path) { write(path, png(i)); }
static void readPixels(Cel &c, const QImage &i) {
  auto img = i.convertToFormat(QImage::Format_ARGB32);
  require(!img.isNull());
  for (int y = 0; y < i.height(); y++)
    for (int x = 0; x < i.width(); x++)
      c.set(x, y, img.pixel(x, y));
}
Document importPng(const QString &path) {
  QImageReader reader(path, "png");
  reader.setAutoDetectImageFormat(false);
  auto s = reader.size();
  require(fits(s.width(), s.height(), 1, 1),
          tr2("Unreadable PNG or size limit exceeded",
              "PNG okunamadı veya boyut sınırı aşıldı"));
  Document d(s.width(), s.height());
  auto image = reader.read();
  require(image.size() == s, tr2("Could not decode PNG", "PNG çözümlenemedi"));
  readPixels(d.frames[0].cells[0], image);
  return d;
}
void exportSheet(const Document &d, const QString &path) {
  int cols = std::min<int>(d.frames.size(), 8192 / d.w);
  int rows = (int(d.frames.size()) + cols - 1) / cols;
  require(qint64(cols) * rows * d.w * d.h <= 67108864,
          tr2("Sprite sheet too large", "Sprite sheet çok büyük"));
  QImage sheet(cols * d.w, rows * d.h, QImage::Format_ARGB32);
  require(!sheet.isNull());
  sheet.fill(0);
  Array frames;
  for (int i = 0; i < int(d.frames.size()); i++) {
    int x = i % cols * d.w, y = i / cols * d.h;
    auto img = render(d, i);
    for (int j = 0; j < d.h; j++)
      memcpy(sheet.scanLine(y + j) + 4 * x, img.constScanLine(j), d.w * 4);
    frames.append(Json{{"index", i},
                       {"id", d.frames[i].id},
                       {"x", x},
                       {"y", y},
                       {"w", d.w},
                       {"h", d.h},
                       {"durationMs", d.frames[i].ms},
                       {"tag", QString::fromStdString(d.frames[i].tag)}});
  }
  QFileInfo info(path);
  Json meta{{"version", 1}, {"image", info.fileName()}, {"frames", frames}};
  // Stage both files before replacing either output. Each commit is atomic
  // on its own, but two filesystem names cannot be committed as a unit.
  QSaveFile image(path);
  QSaveFile json(info.dir().filePath(info.completeBaseName() + ".json"));
  const auto data = QJsonDocument(meta).toJson();
  require(image.open(QIODevice::WriteOnly) && json.open(QIODevice::WriteOnly) &&
              sheet.save(&image, "PNG") && json.write(data) == data.size(),
          tr2("Could not prepare PNG and JSON",
              "PNG ve JSON çıktıları hazırlanamadı."));
  require(image.commit(),
          tr2("Could not save sprite sheet", "Sprite sheet kaydedilemedi."));
  require(json.commit(), tr2("PNG saved but JSON update failed",
                             "PNG kaydedildi ancak JSON güncellenemedi."));
}
static QString key(int f, int l) {
  return QString("cells/%1-%2.png").arg(f).arg(l);
}
void save(const Document &d, const QString &path) {
  require(fits(d.w, d.h, d.frames.size(), d.layers.size()),
          tr2("Project exceeds size limits", "Proje boyutu sınırı aşıldı."));
  QSaveFile out(path);
  require(out.open(QIODevice::WriteOnly),
          tr2("Could not open project file", "Proje dosyası açılamadı"));
  std::unique_ptr<archive, decltype(&archive_write_free)> zip(
      archive_write_new(), archive_write_free);
  auto z = zip.get();
  require(z != nullptr);
  require(archive_write_set_format_zip(z) == ARCHIVE_OK);
  archive_write_set_bytes_per_block(z, 0);
  require(archive_write_open(
              z, &out, nullptr,
              [](archive *, void *ctx, const void *data,
                 size_t size) -> la_ssize_t {
                const auto written = static_cast<QSaveFile *>(ctx)->write(
                    static_cast<const char *>(data), size);
                return written == static_cast<qint64>(size) ? written : -1;
              },
              nullptr) == ARCHIVE_OK);
  auto put = [&](QString name, QByteArray bytes) {
    std::unique_ptr<archive_entry, decltype(&archive_entry_free)> e(
        archive_entry_new(), archive_entry_free);
    archive_entry_set_pathname(e.get(), name.toUtf8().constData());
    archive_entry_set_filetype(e.get(), AE_IFREG);
    archive_entry_set_perm(e.get(), 0644);
    archive_entry_set_size(e.get(), bytes.size());
    require(archive_write_header(z, e.get()) == ARCHIVE_OK &&
                archive_write_data(z, bytes.constData(), bytes.size()) ==
                    bytes.size(),
            tr2("ZIP write failed", "ZIP yazılamadı"));
  };
  Array layers, frames;
  for (auto &l : d.layers)
    layers.append(Json{{"id", l.id},
                       {"name", QString::fromStdString(l.name)},
                       {"visible", l.visible},
                       {"locked", l.locked},
                       {"opacity", l.opacity}});
  for (auto &f : d.frames)
    frames.append(Json{
        {"id", f.id}, {"tag", QString::fromStdString(f.tag)}, {"ms", f.ms}});
  put("document.json", QJsonDocument(Json{{"version", 1},
                                          {"nextId", d.next},
                                          {"width", d.w},
                                          {"height", d.h},
                                          {"layers", layers},
                                          {"frames", frames}})
                           .toJson());
  QImage img(d.w, d.h, QImage::Format_ARGB32);
  require(!img.isNull());
  for (auto &f : d.frames)
    for (size_t l = 0; l < d.layers.size(); l++) {
      for (int y = 0; y < d.h; y++)
        for (int x = 0; x < d.w; x++)
          img.setPixel(x, y, f.cells[l].get(x, y));
      put(key(f.id, d.layers[l].id), png(img));
    }
  // Check deferred write errors before replacing the original project.
  require(archive_write_close(z) == ARCHIVE_OK && out.flush() && out.commit(),
          tr2("Could not save project", "Proje kaydedilemedi"));
}
Document load(const QString &path) {
  QFile file(path);
  require(file.open(QIODevice::ReadOnly) && file.size() <= 384LL * 1024 * 1024,
          tr2("Cannot open project or file is too large",
              "Proje açılamadı veya çok büyük"));
  auto raw = file.readAll();
  require(raw.size() == file.size());
  std::unique_ptr<archive, decltype(&archive_read_free)> zip(archive_read_new(),
                                                             archive_read_free);
  auto z = zip.get();
  require(z != nullptr);
  archive_read_support_format_zip(z);
  require(archive_read_open_memory(z, raw.constData(), raw.size()) ==
          ARCHIVE_OK);
  QHash<QString, QByteArray> entries;
  archive_entry *e;
  int rc;
  qint64 budget = 384LL * 1024 * 1024;
  while ((rc = archive_read_next_header(z, &e)) == ARCHIVE_OK) {
    require(archive_entry_filetype(e) == AE_IFREG && archive_entry_pathname(e));
    auto name = QString::fromUtf8(archive_entry_pathname(e));
    auto n = archive_entry_size(e);
    require(n > 0 && n <= 24 * 1024 * 1024 && (budget -= n) >= 0 &&
            entries.size() < 65537 && !entries.contains(name));
    QByteArray data(n, Qt::Uninitialized);
    require(archive_read_data(z, data.data(), n) == n);
    char extra;
    require(archive_read_data(z, &extra, 1) == 0);
    entries.insert(name, data);
  }
  require(rc == ARCHIVE_EOF);
  auto meta = QJsonDocument::fromJson(entries.take("document.json")).object();
  require(meta["version"].toInt() == 1,
          tr2("Unsupported project format", "Desteklenmeyen proje biçimi"));
  auto ls = meta["layers"].toArray(), fs = meta["frames"].toArray();
  int w = meta["width"].toInt(), h = meta["height"].toInt();
  require(fits(w, h, fs.size(), ls.size()) &&
          entries.size() == fs.size() * ls.size());
  Document d(w, h);
  d.layers.clear();
  d.frames.clear();
  std::set<int> ids;
  auto id = [&](Json obj) {
    int n = obj["id"].toInt();
    require(n > 0 && n < 1000000000 && ids.insert(n).second);
    d.next = std::max(d.next, n + 1);
    return n;
  };
  for (auto v : ls) {
    auto o = v.toObject();
    int a = o["opacity"].toInt(-1);
    require(o["visible"].isBool() && a >= 0 && a <= 255 &&
            o["name"].isString() && o["name"].toString().size() <= 256);
    d.layers.push_back({id(o), o["name"].toString().toStdString(),
                        o["visible"].toBool(), a, o["locked"].toBool()});
  }
  for (auto v : fs) {
    auto o = v.toObject();
    Frame f{id(o), o["ms"].toInt(), {}};
    require(o["tag"].toString().size() <= 80);
    f.tag = o["tag"].toString().toStdString();
    require(f.ms >= 10 && f.ms <= 60000);
    for (auto &l : d.layers) {
      auto bytes = entries.take(key(f.id, l.id));
      QBuffer buffer(&bytes);
      buffer.open(QIODevice::ReadOnly);
      QImageReader reader(&buffer, "png");
      reader.setAutoDetectImageFormat(false);
      require(reader.size() == QSize(w, h));
      auto img = reader.read();
      require(img.size() == QSize(w, h));
      readPixels(f.cells.emplace_back(w, h), img);
    }
    d.frames.push_back(std::move(f));
  }
  d.next = meta["nextId"].toInt(d.next);
  require(d.next > *ids.rbegin() && d.next < 1000000000);
  return d;
}
} // namespace spr
