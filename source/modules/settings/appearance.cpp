#include "poket/appearance.hpp"

namespace poket::music {

const char* accentLabel(AccentColor color) {
    switch (color) {
        case AccentColor::Mint: return "Accent: Mint";
        case AccentColor::Amber: return "Accent: Amber";
        case AccentColor::Ice: return "Accent: Ice";
        case AccentColor::Peach: return "Accent: Peach";
    }
    return "Accent: Peach";
}

const char* displayLabel(PlayerDisplay display) {
    switch (display) {
        case PlayerDisplay::Cover: return "Display: Cover";
        case PlayerDisplay::Spectrum: return "Display: Spectrum";
        case PlayerDisplay::Compact: return "Display: Compact";
    }
    return "Display: Cover";
}

} // namespace poket::music
