#include "theme.hpp"

namespace poket::music {
namespace {

constexpr u32 rgb(unsigned value) {
    return C2D_Color32((value >> 16) & 255, (value >> 8) & 255, value & 255, 255);
}

constexpr Palette graphite{
    rgb(0x10171D), rgb(0x19242D), rgb(0x24343E), rgb(0x344952),
    rgb(0xF5F0E7), rgb(0xABBCC1), rgb(0xA9E3C3), rgb(0x162C25),
    rgb(0x28463E), rgb(0x132523), rgb(0x35514A), rgb(0xFFC4BA),
};

constexpr Palette daylight{
    rgb(0xF5F1E7), rgb(0xFFFDF5), rgb(0xE8EEE6), rgb(0xC0CAC1),
    rgb(0x192A28), rgb(0x495F58), rgb(0x27684F), rgb(0xFFFFFF),
    rgb(0xBCD9C6), rgb(0x1C3C34), rgb(0x47665C), rgb(0x9B3129),
};

} // namespace

Palette palette(bool light, AccentColor accent) {
    auto selected = light ? daylight : graphite;
    switch (accent) {
        case AccentColor::Mint: break;
        case AccentColor::Amber:
            selected.accent = rgb(light ? 0x8A540C : 0xFFD28C);
            selected.onAccent = rgb(light ? 0xFFFFFF : 0x34250E);
            selected.cover = rgb(light ? 0xF4DAB3 : 0x4A3726);
            break;
        case AccentColor::Ice:
            selected.accent = rgb(light ? 0x285E8E : 0xA5D5FF);
            selected.onAccent = rgb(light ? 0xFFFFFF : 0x152A3C);
            selected.cover = rgb(light ? 0xC9DFF0 : 0x263C50);
            break;
    }
    return selected;
}

} // namespace poket::music
