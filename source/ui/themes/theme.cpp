#include "theme.hpp"

namespace poket::music {
namespace {

constexpr u32 rgb(unsigned value) {
    return C2D_Color32((value >> 16) & 255, (value >> 8) & 255, value & 255, 255);
}

constexpr Palette graphite{
    rgb(0x191536), rgb(0x302750), rgb(0x49386E), rgb(0x665084),
    rgb(0xFFF0DE), rgb(0xD2BDE5), rgb(0xFFC28F), rgb(0x2D2047),
    rgb(0x503768), rgb(0x231A43), rgb(0x7961A0), rgb(0xFFACBC), rgb(0x130E2A),
};

constexpr Palette daylight{
    rgb(0xEEE0EF), rgb(0xFFF1E6), rgb(0xF5D8E4), rgb(0xC398B7),
    rgb(0x39264E), rgb(0x655071), rgb(0x943F55), rgb(0xFFFFFF),
    rgb(0xEEC6D9), rgb(0x593B6E), rgb(0xA275AA), rgb(0x9B3129), rgb(0x382547),
};

} // namespace

Palette palette(bool light, AccentColor accent) {
    auto selected = light ? daylight : graphite;
    switch (accent) {
        case AccentColor::Peach: break;
        case AccentColor::Mint:
            selected.accent = rgb(light ? 0x27684F : 0xA9E3C3);
            selected.onAccent = rgb(light ? 0xFFFFFF : 0x162C25);
            break;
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
