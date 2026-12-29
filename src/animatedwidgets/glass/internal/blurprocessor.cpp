#include "animatedwidgets/glass/internal/blurprocessor.h"

#include <QElapsedTimer>
#include <QVector>
#include <QtMath>

#include <algorithm>
#include <array>
#include <cmath>

#ifdef ANIMATEDWIDGETS_GLASS_HAS_AVX2
#include "animatedwidgets/glass/internal/gaussianavx2.h"
#ifdef _MSC_VER
#include <intrin.h>
#endif
#endif

namespace animatedwidgets::glassdetail {
namespace {

constexpr int weightScale = 1 << 16;
constexpr QRgb redMask = 0x00ff0000;
constexpr QRgb greenMask = 0x0000ff00;
constexpr QRgb blueMask = 0x000000ff;
constexpr QRgb alphaMask = 0xff000000;
constexpr quint64 rounding = weightScale / 2;
constexpr quint64 packedRounding = rounding | (rounding << 24);
constexpr auto pixelFormat = QImage::Format_ARGB32_Premultiplied;

struct Workspace {
    int kernelRadius = 0;
    QVector<int> kernel;
    QImage horizontal;
    QVector<QRgb> padded;
    QVector<const QRgb*> rows;
    QVector<quint64> sums;
};

#ifdef ANIMATEDWIDGETS_GLASS_HAS_AVX2
bool supportsAvx2() {
#ifdef _MSC_VER
    static const bool available = [] {
        int registers[4];
        __cpuid(registers, 0);
        if (registers[0] < 7)
            return false;
        __cpuidex(registers, 1, 0);
        constexpr int avxAndOsxsave = (1 << 28) | (1 << 27);
        if ((registers[2] & avxAndOsxsave) != avxAndOsxsave || (_xgetbv(0) & 6) != 6)
            return false;
        __cpuidex(registers, 7, 0);
        return (registers[1] & (1 << 5)) != 0;
    }();
    return available;
#else
    return __builtin_cpu_supports("avx2");
#endif
}
#endif

template <bool horizontal>
QImage referenceConvolve(const QImage& input, const QVector<int>& kernel) {
    QImage output(input.size(), pixelFormat);
    if (output.isNull())
        return {};
    const int radius = int(kernel.size()) / 2;
    const int width = input.width();
    const int height = input.height();
    const auto* base = reinterpret_cast<const QRgb*>(input.constBits());
    const auto stride = input.bytesPerLine() / qsizetype(sizeof(QRgb));
    const int* weights = kernel.constData();
    for (int y = 0; y < height; ++y) {
        auto* destination = reinterpret_cast<QRgb*>(output.scanLine(y));
        for (int x = 0; x < width; ++x) {
            int red = weightScale / 2;
            int green = red;
            int blue = red;
            int alpha = red;
            for (int offset = -radius; offset <= radius; ++offset) {
                const int sx = horizontal ? qBound(0, x + offset, width - 1) : x;
                const int sy = horizontal ? y : qBound(0, y + offset, height - 1);
                const QRgb pixel = base[sy * stride + sx];
                const int weight = weights[offset + radius];
                red += qRed(pixel) * weight;
                green += qGreen(pixel) * weight;
                blue += qBlue(pixel) * weight;
                alpha += qAlpha(pixel) * weight;
            }
            destination[x] = qRgba(red / weightScale, green / weightScale, blue / weightScale, alpha / weightScale);
        }
    }
    return output;
}

QVector<int> gaussianKernel(int radius) {
    const qreal sigma = qMax(0.5, radius / 3.0);
    QVector<qreal> weights(radius * 2 + 1);
    qreal sum = 0.0;
    for (int i = -radius; i <= radius; ++i) {
        const qreal weight = qExp(-(i * qreal(i)) / (2.0 * sigma * sigma));
        weights[i + radius] = weight;
        sum += weight;
    }

    QVector<int> kernel(weights.size());
    int normalizedSum = 0;
    for (int i = 0; i < weights.size(); ++i) {
        kernel[i] = qRound(weights[i] * weightScale / sum);
        normalizedSum += kernel[i];
    }
    kernel[radius] += weightScale - normalizedSum;
    return kernel;
}

template <bool horizontal>
void convolve(const QImage& input, QImage& output, const QVector<int>& kernel, Workspace& workspace, bool useAvx2) {
    const int radius = int(kernel.size()) / 2;
    const int width = input.width();
    const int height = input.height();
    const auto* base = reinterpret_cast<const QRgb*>(input.constBits());
    const auto stride = input.bytesPerLine() / qsizetype(sizeof(QRgb));
    const int* weights = kernel.constData() + radius;
    if constexpr (horizontal)
        workspace.padded.resize(width + 2 * radius);
    else
        workspace.rows.resize(kernel.size());
    QRgb* paddedRow = horizontal ? workspace.padded.data() : nullptr;
    auto** rows = horizontal ? nullptr : workspace.rows.data() + radius;

    for (int y = 0; y < height; ++y) {
        const QRgb* scan = base + y * stride;
        if constexpr (horizontal) {
            std::fill_n(paddedRow, radius, scan[0]);
            std::copy_n(scan, width, paddedRow + radius);
            std::fill_n(paddedRow + radius + width, radius, scan[width - 1]);
            scan = paddedRow + radius;
        } else {
            for (int offset = -radius; offset <= radius; ++offset) {
                const int row = y + qBound(-y, offset, height - 1 - y);
                rows[offset] = base + row * stride;
            }
        }

        auto* destination = reinterpret_cast<QRgb*>(output.scanLine(y));
        int firstScalarPixel = 0;
#ifdef ANIMATEDWIDGETS_GLASS_HAS_AVX2
        if (useAvx2) {
            firstScalarPixel = width / 8 * 8;
            if constexpr (horizontal)
                gaussianHorizontalAvx2(scan, destination, firstScalarPixel, weights, radius);
            else
                gaussianVerticalAvx2(rows, destination, firstScalarPixel, weights, radius);
        }
#else
        Q_UNUSED(useAvx2);
#endif
        for (int x = firstScalarPixel; x < width; ++x) {
            const auto* pixel = scan + x;
            const QRgb center = *pixel;
            const quint64 redBlue = (quint64(center & redMask) << 8) | (center & blueMask);
            const quint64 alphaGreen = (center & alphaMask) | ((center & greenMask) >> 8);
            quint64 redBlueSum = packedRounding + redBlue * weights[0];
            quint64 alphaGreenSum = packedRounding + alphaGreen * weights[0];
            for (int offset = 1; offset <= radius; ++offset) {
                const QRgb before = horizontal ? pixel[-offset] : rows[-offset][x];
                const QRgb after = horizontal ? pixel[offset] : rows[offset][x];
                const quint64 redBluePair = (quint64((before & redMask) + (after & redMask)) << 8)
                    + (before & blueMask) + (after & blueMask);
                const quint64 alphaGreenPair = quint64(before & alphaMask) + (after & alphaMask)
                    + (((before & greenMask) + (after & greenMask)) >> 8);
                redBlueSum += redBluePair * weights[offset];
                alphaGreenSum += alphaGreenPair * weights[offset];
            }
            destination[x] = QRgb(((redBlueSum >> 24) & redMask) | ((redBlueSum >> 16) & blueMask)
                | ((alphaGreenSum >> 16) & alphaMask) | ((alphaGreenSum >> 8) & greenMask));
        }
    }
}

std::array<int, 3> boxWidths(qreal sigma) {
    const qreal ideal = qSqrt(4.0 * sigma * sigma + 1.0);
    const int lower = qFloor(ideal) | 1;
    const int narrow = lower > ideal ? lower - 2 : lower;
    const int wide = narrow + 2;
    const qreal narrowCount = (3.0 * wide * wide - 3.0 - 12.0 * sigma * sigma)
        / (wide * wide - narrow * narrow);
    std::array<int, 3> result;
    result.fill(wide);
    std::fill_n(result.begin(), qBound(0, qRound(narrowCount), 3), narrow);
    return result;
}

quint64 boxChannels(QRgb pixel) {
    return qBlue(pixel) | (quint64(qGreen(pixel)) << 16)
        | (quint64(qRed(pixel)) << 32) | (quint64(qAlpha(pixel)) << 48);
}

QRgb boxAverage(quint64 sum, quint32 reciprocal, quint32 roundingOffset) {
    const auto average = [=](int shift) {
        const quint32 channel = quint32((sum >> shift) & 0xffff);
        return ((channel + roundingOffset) * reciprocal) >> 24;
    };
    return qRgba(average(32), average(16), average(0), average(48));
}

void boxHorizontal(const QImage& input, QImage& output, int width) {
    const int radius = width / 2;
    const int last = input.width() - 1;
    const quint32 reciprocal = ((1u << 24) + width - 1) / width;
    for (int y = 0; y < input.height(); ++y) {
        const auto* src = reinterpret_cast<const QRgb*>(input.constScanLine(y));
        auto* dst = reinterpret_cast<QRgb*>(output.scanLine(y));
        quint64 sum = boxChannels(src[0]) * (radius + 1);
        for (int i = 1; i <= radius; ++i)
            sum += boxChannels(src[qMin(i, last)]);
        for (int x = 0; x < last; ++x) {
            dst[x] = boxAverage(sum, reciprocal, radius);
            sum -= boxChannels(src[qMax(0, x - radius)]);
            sum += boxChannels(src[x + qMin(radius + 1, last - x)]);
        }
        dst[last] = boxAverage(sum, reciprocal, radius);
    }
}

void boxVertical(const QImage& input, QImage& output, int width, QVector<quint64>& buffer) {
    const int radius = width / 2;
    const int last = input.height() - 1;
    const quint32 reciprocal = ((1u << 24) + width - 1) / width;
    buffer.resize(input.width());
    auto* sums = buffer.data();
    const auto row = [&input](int y) { return reinterpret_cast<const QRgb*>(input.constScanLine(y)); };
    const auto* first = row(0);
    for (int x = 0; x < input.width(); ++x)
        sums[x] = boxChannels(first[x]) * (radius + 1);
    for (int i = 1; i <= radius; ++i) {
        const auto* src = row(qMin(i, last));
        for (int x = 0; x < input.width(); ++x)
            sums[x] += boxChannels(src[x]);
    }
    for (int y = 0; y < input.height(); ++y) {
        auto* dst = reinterpret_cast<QRgb*>(output.scanLine(y));
        const auto* before = row(qMax(0, y - radius));
        const auto* after = row(y + qMin(radius + 1, last - y));
        for (int x = 0; x < input.width(); ++x) {
            dst[x] = boxAverage(sums[x], reciprocal, radius);
            sums[x] += boxChannels(after[x]) - boxChannels(before[x]);
        }
    }
}

void allocateImage(QImage& image, const QSize& size, BlurTimings& timings) {
    if (image.size() != size) {
        image = QImage(size, pixelFormat);
        ++timings.imageAllocations;
    }
}

} // namespace

bool BlurProcessor::hasSimdGaussianSupport() {
#ifdef ANIMATEDWIDGETS_GLASS_HAS_AVX2
    return supportsAvx2();
#else
    return false;
#endif
}

QImage BlurProcessor::processProfiled(const QImage& source, const BlurOptions& options, BlurTimings& timings) {
    timings = {};
    QElapsedTimer timer;
    timer.start();
    auto output = process(source, options);
    timings.totalNs = timer.nsecsElapsed();
    return output;
}

QImage CpuGaussianBlur::process(const QImage& source, const BlurOptions& options) {
    BlurTimings timings;
    return processProfiled(source, options, timings);
}

QImage CpuGaussianBlur::processProfiled(const QImage& source, const BlurOptions& options, BlurTimings& timings) {
    timings = {};
    if (source.isNull())
        return {};

    QElapsedTimer timer;
    timer.start();
    qint64 previous = 0;
    const auto mark = [&](qint64& stage) {
        const qint64 now = timer.nsecsElapsed();
        stage += now - previous;
        previous = now;
    };

    QImage input = source.convertToFormat(pixelFormat);
    timings.imageAllocations += source.format() != pixelFormat;
    mark(timings.formatNs);
    if (input.isNull() || options.radius <= 0) {
        timings.totalNs = timer.nsecsElapsed();
        return input;
    }

    const qreal ratio = qBound(0.125, options.downsampleRatio, 1.0);
    const QSize sampleSize(qMax(1, qRound(input.width() * ratio)),
                           qMax(1, qRound(input.height() * ratio)));
    if (sampleSize != input.size()) {
        input = input.scaled(sampleSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        ++timings.imageAllocations;
    }
    mark(timings.downsampleNs);
    if (input.isNull()) {
        timings.totalNs = timer.nsecsElapsed();
        return {};
    }

    const qreal pixelRadius = options.radius * source.devicePixelRatio() * ratio;
    const int radius = qRound(qBound(1.0, pixelRadius, 256.0));
    const GlassStyle::BlurAlgorithm effectiveAlgorithm =
        options.algorithm == GlassStyle::BlurAlgorithm::Auto
            ? (BlurProcessor::hasSimdGaussianSupport()
                   ? GlassStyle::BlurAlgorithm::SimdGaussian
                   : GlassStyle::BlurAlgorithm::OptimizedGaussian)
            : options.algorithm;

    QImage output;
    if (effectiveAlgorithm == GlassStyle::BlurAlgorithm::OriginalGaussian) {
        const auto kernel = gaussianKernel(radius);
        mark(timings.kernelNs);
        const QImage horizontal = referenceConvolve<true>(input, kernel);
        ++timings.imageAllocations;
        mark(timings.horizontalNs);
        if (!horizontal.isNull()) {
            output = referenceConvolve<false>(horizontal, kernel);
            ++timings.imageAllocations;
        }
        mark(timings.verticalNs);
        timings.scratchBytes = horizontal.sizeInBytes();
    } else {
        thread_local Workspace workspace;
        if (effectiveAlgorithm == GlassStyle::BlurAlgorithm::BoxGaussian) {
            const auto widths = boxWidths(qMax(0.5, radius / 3.0));
            mark(timings.kernelNs);
            const QImage* passes = &input;
            for (int width : widths) {
                if (width == 1)
                    continue;
                allocateImage(workspace.horizontal, sampleSize, timings);
                if (workspace.horizontal.isNull()) {
                    output = {};
                    break;
                }
                boxHorizontal(*passes, workspace.horizontal, width);
                mark(timings.horizontalNs);
                allocateImage(output, sampleSize, timings);
                if (output.isNull())
                    break;
                boxVertical(workspace.horizontal, output, width, workspace.sums);
                mark(timings.verticalNs);
                passes = &output;
            }
            if (widths.back() == 1)
                output = input;
        } else {
#ifdef ANIMATEDWIDGETS_GLASS_HAS_AVX2
            const bool useAvx2 = effectiveAlgorithm == GlassStyle::BlurAlgorithm::SimdGaussian
                && sampleSize.width() >= 8 && supportsAvx2();
#else
            constexpr bool useAvx2 = false;
#endif
            if (workspace.kernelRadius != radius) {
                workspace.kernel = gaussianKernel(radius);
                workspace.kernelRadius = radius;
            }
            mark(timings.kernelNs);
            allocateImage(workspace.horizontal, sampleSize, timings);
            if (!workspace.horizontal.isNull()) {
                convolve<true>(input, workspace.horizontal, workspace.kernel, workspace, useAvx2);
                mark(timings.horizontalNs);
                allocateImage(output, sampleSize, timings);
                if (!output.isNull()) {
                    convolve<false>(workspace.horizontal, output, workspace.kernel, workspace, useAvx2);
                    timings.usedAvx2 = useAvx2;
                }
                mark(timings.verticalNs);
            }
        }
        timings.scratchBytes = workspace.horizontal.sizeInBytes()
            + qint64(workspace.padded.capacity()) * sizeof(QRgb)
            + qint64(workspace.rows.capacity()) * sizeof(const QRgb*)
            + qint64(workspace.sums.capacity()) * sizeof(quint64)
            + qint64(workspace.kernel.capacity()) * sizeof(int);
    }

    previous = timer.nsecsElapsed();
    if (options.output == GlassStyle::BlurOutput::FullResolution && !output.isNull() && output.size() != source.size()) {
        output = output.scaled(source.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        ++timings.imageAllocations;
    }
    mark(timings.upsampleNs);
    if (!output.isNull()) {
        const qreal scale = options.output == GlassStyle::BlurOutput::SampledResolution ? ratio : 1.0;
        output.setDevicePixelRatio(source.devicePixelRatio() * scale);
    }
    timings.totalNs = timer.nsecsElapsed();
    return output;
}

QImage GlassColorProcessor::adjustColor(const QImage& image, qreal saturation, qreal brightness, qreal hueDegrees) {
    if (image.isNull() || (qFuzzyCompare(saturation, 1.0) && qFuzzyCompare(brightness, 1.0) && qFuzzyIsNull(hueDegrees)))
        return image;

    const qreal hueShift = std::fmod(hueDegrees / 60.0, 6.0);
    const qreal intensity = saturation * brightness;
    const qreal gray = (1.0 - saturation) * brightness;
    const qreal redGray = 0.2126 * gray;
    const qreal greenGray = 0.7152 * gray;
    const qreal blueGray = 0.0722 * gray;

    QImage output = image.convertToFormat(pixelFormat);
    for (int y = 0; y < output.height(); ++y) {
        auto* line = reinterpret_cast<QRgb*>(output.scanLine(y));
        for (int x = 0; x < output.width(); ++x) {
            const QRgb pixel = line[x];
            const int alpha = qAlpha(pixel);
            if (alpha == 0) {
                line[x] = 0;
                continue;
            }
            const qreal luma = redGray * qRed(pixel) + greenGray * qGreen(pixel) + blueGray * qBlue(pixel);
            const auto channel = [=](int value) { return qBound(0, qRound(luma + value * intensity), alpha); };
            int red = channel(qRed(pixel));
            int green = channel(qGreen(pixel));
            int blue = channel(qBlue(pixel));
            if (!qFuzzyIsNull(hueShift)) {
                const int high = std::max({red, green, blue});
                const int low = std::min({red, green, blue});
                const int chroma = high - low;
                if (chroma > 0) {
                    qreal hue = red == high ? (green - blue) / qreal(chroma)
                        : green == high ? 2.0 + (blue - red) / qreal(chroma)
                                        : 4.0 + (red - green) / qreal(chroma);
                    hue += hueShift;
                    hue -= 6.0 * qFloor(hue / 6.0);
                    const int sector = int(hue) % 6;
                    const int ramp = qRound((hue - int(hue)) * chroma);
                    const int up = low + ramp;
                    const int down = high - ramp;
                    const int channels[6][3] = {{high, up, low}, {down, high, low}, {low, high, up},
                                                {low, down, high}, {up, low, high}, {high, low, down}};
                    red = channels[sector][0];
                    green = channels[sector][1];
                    blue = channels[sector][2];
                }
            }
            line[x] = qRgba(red, green, blue, alpha);
        }
    }
    return output;
}

} // namespace animatedwidgets::glassdetail
