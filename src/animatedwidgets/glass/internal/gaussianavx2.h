#pragma once

#include <QRgb>

namespace animatedwidgets::glassdetail {

// Width must be a multiple of eight. Source rows include the clamped padding samples.
void gaussianHorizontalAvx2(const QRgb* source, QRgb* output, int width, const int* weights, int radius);
void gaussianVerticalAvx2(const QRgb* const* rows, QRgb* output, int width, const int* weights, int radius);

} // namespace animatedwidgets::glassdetail
