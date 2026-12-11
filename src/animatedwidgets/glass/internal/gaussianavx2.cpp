#include "animatedwidgets/glass/internal/gaussianavx2.h"

#include <immintrin.h>

namespace animatedwidgets::glassdetail {
namespace {

template <bool horizontal>
void convolveAvx2(const QRgb* source, const QRgb* const* rows, QRgb* output,
                  int width, const int* weights, int radius) {
    const auto channelMask = _mm256_set1_epi32(255);
    const auto pairMask = _mm256_set1_epi32(0x00ff00ff);
    const auto pairLowMask = _mm256_set1_epi32(0x0000ffff);
    const auto round = _mm256_set1_epi32(1 << 15);
    const auto centerWeight = _mm256_set1_epi32(weights[0]);

    for (int x = 0; x < width; x += 8) {
        const auto center = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(source + x));
        auto blue = _mm256_add_epi32(round, _mm256_mullo_epi32(_mm256_and_si256(center, channelMask), centerWeight));
        auto green = _mm256_add_epi32(round, _mm256_mullo_epi32(
            _mm256_and_si256(_mm256_srli_epi32(center, 8), channelMask), centerWeight));
        auto red = _mm256_add_epi32(round, _mm256_mullo_epi32(
            _mm256_and_si256(_mm256_srli_epi32(center, 16), channelMask), centerWeight));
        auto alpha = _mm256_add_epi32(round, _mm256_mullo_epi32(_mm256_srli_epi32(center, 24), centerWeight));

        for (int offset = 1; offset <= radius; ++offset) {
            const auto* before = horizontal ? source + x - offset : rows[-offset] + x;
            const auto* after = horizontal ? source + x + offset : rows[offset] + x;
            const auto left = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(before));
            const auto right = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(after));
            const auto weight = _mm256_set1_epi32(weights[offset]);

            const auto even = _mm256_add_epi32(_mm256_and_si256(left, pairMask),
                                               _mm256_and_si256(right, pairMask));
            const auto odd = _mm256_add_epi32(_mm256_and_si256(_mm256_srli_epi32(left, 8), pairMask),
                                              _mm256_and_si256(_mm256_srli_epi32(right, 8), pairMask));
            blue = _mm256_add_epi32(blue, _mm256_mullo_epi32(_mm256_and_si256(even, pairLowMask), weight));
            green = _mm256_add_epi32(green, _mm256_mullo_epi32(_mm256_and_si256(odd, pairLowMask), weight));
            red = _mm256_add_epi32(red, _mm256_mullo_epi32(_mm256_srli_epi32(even, 16), weight));
            alpha = _mm256_add_epi32(alpha, _mm256_mullo_epi32(_mm256_srli_epi32(odd, 16), weight));
        }

        const auto blueGreen = _mm256_or_si256(_mm256_srli_epi32(blue, 16),
                                               _mm256_slli_epi32(_mm256_srli_epi32(green, 16), 8));
        const auto redAlpha = _mm256_or_si256(_mm256_slli_epi32(_mm256_srli_epi32(red, 16), 16),
                                              _mm256_slli_epi32(_mm256_srli_epi32(alpha, 16), 24));
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(output + x),
                            _mm256_or_si256(blueGreen, redAlpha));
    }
}

} // namespace

void gaussianHorizontalAvx2(const QRgb* source, QRgb* output, int width, const int* weights, int radius) {
    convolveAvx2<true>(source, nullptr, output, width, weights, radius);
}

void gaussianVerticalAvx2(const QRgb* const* rows, QRgb* output, int width, const int* weights, int radius) {
    convolveAvx2<false>(rows[0], rows, output, width, weights, radius);
}

} // namespace animatedwidgets::glassdetail
