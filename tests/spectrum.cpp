#include "poket/appearance.hpp"
#include "poket/spectrum.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>

using namespace poket::music;

static_assert(nextDisplay(PlayerDisplay::Cover) == PlayerDisplay::Spectrum);
static_assert(nextDisplay(PlayerDisplay::Spectrum) == PlayerDisplay::Compact);
static_assert(nextDisplay(PlayerDisplay::Compact) == PlayerDisplay::Cover);
static_assert(nextAccent(AccentColor::Ice) == AccentColor::Peach);
static_assert(nextAccent(AccentColor::Peach) == AccentColor::Mint);

int main() {
    SpectrumAnalyzer analyzer;
    constexpr auto frames = SpectrumAnalyzer::windowSize;
    std::array<std::int16_t, frames> mono{};
    std::array<std::int16_t, frames * 2> stereo{};
    const auto sample = [](unsigned i, unsigned bin) {
        return static_cast<std::int16_t>(16000 * std::sin(6.28318530718 * i * bin / frames));
    };

    assert(analyzer.analyze(mono.data(), frames, 1) == Spectrum{});
    mono.fill(12000);
    assert(analyzer.analyze(mono.data(), frames, 1) == Spectrum{});
    assert(analyzer.analyze(nullptr, frames, 1) == Spectrum{});
    assert(analyzer.analyze(mono.data(), frames, 3) == Spectrum{});

    for (unsigned i = 0; i < frames; ++i) {
        mono[i] = sample(i, 11);
        stereo[2 * i] = mono[i];
        stereo[2 * i + 1] = -mono[i];
    }
    const auto low = analyzer.analyze(mono.data(), frames, 1);
    assert(low[5] >= 65 && low[5] <= 75);
    assert(std::max_element(low.begin(), low.end()) == low.begin() + 5);
    assert(analyzer.analyze(stereo.data(), frames, 2) == low);
    for (unsigned i = 0; i < frames; ++i) mono[i] = sample(i, 80);
    const auto high = analyzer.analyze(mono.data(), frames, 1);
    assert(std::max_element(high.begin(), high.end()) == high.begin() + 10);
    assert(analyzer.analyze(mono.data(), 0, 1) == Spectrum{});
    const auto shortBlock = analyzer.analyze(mono.data(), 80, 1);
    assert(*std::max_element(shortBlock.begin(), shortBlock.end()) < high[10]);
}
