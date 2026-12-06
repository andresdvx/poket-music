#pragma once

#include <array>
#include <cstdint>

namespace poket::music {

inline constexpr unsigned spectrumBands = 12;
using Spectrum = std::array<std::uint8_t, spectrumBands>;

class SpectrumAnalyzer {
public:
    static constexpr unsigned windowSize = 512;
    SpectrumAnalyzer();
    Spectrum analyze(const std::int16_t* pcm, unsigned frames, unsigned channels);

private:
    std::array<float, windowSize> window_{};
    std::array<float, windowSize / 2> cosine_{};
    std::array<float, windowSize / 2> sine_{};
    std::array<float, windowSize> real_{};
    std::array<float, windowSize> imag_{};
};

} // namespace poket::music
