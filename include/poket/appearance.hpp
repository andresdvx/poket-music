#pragma once

namespace poket::music {

enum class AccentColor { Mint, Amber, Ice, Peach };
enum class PlayerDisplay { Cover, Spectrum, Compact };

constexpr AccentColor nextAccent(AccentColor color) {
    return color == AccentColor::Mint ? AccentColor::Amber
         : color == AccentColor::Amber ? AccentColor::Ice
         : color == AccentColor::Ice ? AccentColor::Peach : AccentColor::Mint;
}

constexpr PlayerDisplay nextDisplay(PlayerDisplay display) {
    return display == PlayerDisplay::Cover ? PlayerDisplay::Spectrum
         : display == PlayerDisplay::Spectrum ? PlayerDisplay::Compact : PlayerDisplay::Cover;
}

const char* accentLabel(AccentColor color);
const char* displayLabel(PlayerDisplay display);

} // namespace poket::music
