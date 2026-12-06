#pragma once

#include "poket/navigation.hpp"
#include "ui/themes/theme.hpp"

namespace poket::music {

struct InkPoint {
    float x;
    float y;
};

u32 tint(u32 base, u32 pigment, unsigned amount);
void inkTriangle(InkPoint a, InkPoint b, InkPoint c, u32 color);
void brushStroke(InkPoint start, InkPoint end, float width, u32 color);
void inkPanel(Rect bounds, int cut, const Palette& theme, u32 rim, u32 fill);
void inkMeter(Rect bounds, int fill, const Palette& theme);
void inkDisc(InkPoint center, float radius, u32 highlight, u32 shade);

} // namespace poket::music
