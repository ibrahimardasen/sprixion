#pragma once
#include "document.h"
#include <QImage>
namespace spr {
QImage render(const Document &, int);
void save(const Document &, const QString &);
Document load(const QString &);
void exportSheet(const Document &, const QString &);
void writePng(const QImage &, const QString &);
Document importPng(const QString &);
constexpr int limit = 2048;
bool fits(int w, int h, int frames, int layers);
} // namespace spr
