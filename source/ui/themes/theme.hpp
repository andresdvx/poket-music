#pragma once

#include <citro2d.h>
#include "poket/appearance.hpp"

namespace poket::music {

struct Palette {
    u32 background;
    u32 panel;
    u32 raised;
    u32 line;
    u32 text;
    u32 muted;
    u32 accent;
    u32 onAccent;
    u32 cover;
    u32 record;
    u32 groove;
    u32 error;
    u32 ink;
};

Palette palette(bool light, AccentColor accent);

} // namespace poket::music
