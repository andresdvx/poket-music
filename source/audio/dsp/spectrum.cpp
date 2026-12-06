#include "poket/spectrum.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace poket::music {
namespace {
constexpr float tau = 6.28318530718f;
constexpr std::array<unsigned, spectrumBands + 1> bandEdges{1, 2, 3, 4, 6, 9, 13, 19, 28, 41, 61, 94, 256};
}

SpectrumAnalyzer::SpectrumAnalyzer() {
    for (unsigned i = 0; i < windowSize; ++i) {
        const float hann = 0.5f * (1.0f - std::cos(tau * i / (windowSize - 1)));
        window_[i] = hann * 4.0f / ((windowSize - 1) * 32768.0f);
    }
    for (unsigned i = 0; i < windowSize / 2; ++i) {
        const float phase = -tau * i / windowSize;
        cosine_[i] = std::cos(phase);
        sine_[i] = std::sin(phase);
    }
}

Spectrum SpectrumAnalyzer::analyze(const std::int16_t* pcm, unsigned frames, unsigned channels) {
    Spectrum bands{};
    if (!pcm || !frames || (channels != 1 && channels != 2)) return bands;
    frames = std::min(frames, windowSize);
    float leftMean = 0, rightMean = 0;
    for (unsigned i = 0; i < frames; ++i) {
        leftMean += pcm[i * channels];
        if (channels == 2) rightMean += pcm[i * channels + 1];
    }
    leftMean /= frames;
    rightMean /= frames;
    for (unsigned i = 0; i < windowSize; ++i) {
        real_[i] = i < frames ? (pcm[i * channels] - leftMean) * window_[i] : 0;
        imag_[i] = i < frames && channels == 2 ? (pcm[i * channels + 1] - rightMean) * window_[i] : 0;
    }

    // Bit-reverse the input before the iterative radix-2 butterflies.
    for (unsigned i = 1, j = 0; i < windowSize; ++i) {
        unsigned bit = windowSize / 2;
        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        if (i < j) {
            std::swap(real_[i], real_[j]);
            std::swap(imag_[i], imag_[j]);
        }
    }
    for (unsigned width = 2; width <= windowSize; width *= 2) {
        const unsigned half = width / 2;
        for (unsigned block = 0; block < windowSize; block += width) {
            for (unsigned i = 0; i < half; ++i) {
                const unsigned left = block + i, right = left + half;
                const unsigned phase = i * (windowSize / width);
                const float re = real_[right] * cosine_[phase] - imag_[right] * sine_[phase];
                const float im = real_[right] * sine_[phase] + imag_[right] * cosine_[phase];
                real_[right] = real_[left] - re;
                imag_[right] = imag_[left] - im;
                real_[left] += re;
                imag_[left] += im;
            }
        }
    }
    for (unsigned band = 0; band < bands.size(); ++band) {
        float peak = 0;
        for (unsigned bin = bandEdges[band]; bin < bandEdges[band + 1]; ++bin) {
            const unsigned mirror = windowSize - bin;
            // The mirrored pair preserves stereo energy even for opposite-phase channels.
            const float power = real_[bin] * real_[bin] + imag_[bin] * imag_[bin] +
                                real_[mirror] * real_[mirror] + imag_[mirror] * imag_[mirror];
            peak = std::max(peak, power);
        }
        const auto amplitude = std::sqrt(peak / (2 * channels));
        const auto level = std::sqrt(std::clamp((amplitude - 0.002f) / 0.998f, 0.0f, 1.0f));
        bands[band] = static_cast<std::uint8_t>(level * 100 + 0.5f);
    }
    return bands;
}

} // namespace poket::music
