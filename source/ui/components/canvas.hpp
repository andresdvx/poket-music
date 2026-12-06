#pragma once

#include "poket/navigation.hpp"
#include "ui/themes/theme.hpp"

namespace poket::music {

class Canvas {
public:
    explicit Canvas(C2D_TextBuf buffer) : text_(buffer) {}

    void text(const char* string, float x, float y, float scale, u32 color,
              u32 align = C2D_AlignLeft, float maxWidth = 0) const {
        C2D_Text parsed{};
        C2D_TextParse(&parsed, text_, string);
        C2D_TextOptimize(&parsed);
        if (maxWidth > 0) {
            float width = 0;
            C2D_TextGetDimensions(&parsed, scale, scale, &width, nullptr);
            if (width > maxWidth) scale *= maxWidth / width;
        }
        C2D_DrawText(&parsed, C2D_WithColor | align, x, y, 0.5f, scale, scale, color);
    }

    static void rect(Rect rect, u32 color) {
        C2D_DrawRectSolid(rect.x, rect.y, 0.5f, rect.width, rect.height, color);
    }

    void button(const Control& control, const Palette& theme, bool selected,
                const char* label = nullptr) const {
        const auto r = control.bounds;
        rect(r, selected ? theme.accent : theme.panel);
        text(label ? label : control.label, r.x + r.width / 2.0f,
             r.y + (r.height - 15) / 2.0f, 0.52f,
             selected ? theme.onAccent : theme.text, C2D_AlignCenter);
    }

private:
    C2D_TextBuf text_;
};

} // namespace poket::music
