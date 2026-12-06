#pragma once

#include "ui/components/ink.hpp"

#include <algorithm>

namespace poket::music {

class Canvas {
public:
    explicit Canvas(C2D_TextBuf buffer) : text_(buffer) {}

    void text(const char* string, float x, float y, float scale, u32 color,
              u32 align = C2D_AlignLeft, float maxWidth = 0) const {
        C2D_Text parsed{};
        // DrawText emits vertices immediately, so each label can reuse the scratch buffer.
        C2D_TextBufClear(text_);
        C2D_TextParseLine(&parsed, text_, string, 0);
        C2D_TextOptimize(&parsed);
        if (maxWidth > 0) {
            float width = 0;
            C2D_TextGetDimensions(&parsed, scale, scale, &width, nullptr);
            if (width > maxWidth) scale *= maxWidth / width;
        }
        C2D_DrawText(&parsed, C2D_WithColor | align, x, y, 0.5f, scale, scale, color);
    }

    void scrollingTitle(const char* string, Rect area, float scale, u32 color, u64 elapsedMs) const {
        C2D_Text parsed{};
        C2D_TextBufClear(text_);
        C2D_TextParseLine(&parsed, text_, string, 0);
        C2D_TextOptimize(&parsed);
        float width = 0;
        C2D_TextGetDimensions(&parsed, scale, scale, &width, nullptr);
        float offset = 0;
        if (width > area.width) {
            constexpr unsigned pauseMs = 1100;
            constexpr float speed = 26.0f / 1000;
            const float overflow = width - area.width;
            const auto travel = static_cast<unsigned>(overflow / speed) + 1;
            const auto phase = elapsedMs % (2 * pauseMs + travel);
            if (phase > pauseMs) offset = std::min(overflow, (phase - pauseMs) * speed);
            // Citro2D's tilted bottom projection maps logical x/y to decreasing framebuffer y/x.
            C2D_Flush();
            C3D_SetScissor(GPU_SCISSOR_NORMAL, 240 - area.y - area.height, 320 - area.x - area.width,
                           240 - area.y, 320 - area.x);
        }
        C2D_DrawText(&parsed, C2D_WithColor, area.x - offset, area.y + 3, 0.5f, scale, scale, color);
        if (width > area.width) {
            C2D_Flush();
            C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, 0, 0);
        }
    }

    static void rect(Rect rect, u32 color) {
        C2D_DrawRectSolid(rect.x, rect.y, 0.5f, rect.width, rect.height, color);
    }

    static void card(Rect r, int cut, const Palette& theme, u32 border, u32 fill) {
        inkPanel(r, cut, theme, border, fill);
    }

    void button(const Control& control, const Palette& theme, bool selected,
                const char* label = nullptr, bool enabled = true) const {
        const auto r = control.bounds;
        card(r, 6, theme, selected ? tint(theme.accent, theme.text, 106) : theme.line,
             selected ? theme.accent : theme.panel);
        const float scale = r.height <= 21 ? 0.42f : 0.51f;
        text(label ? label : control.label, r.x + r.width / 2.0f,
             r.y + (r.height - 30 * scale) / 2.0f, scale,
             selected ? theme.onAccent : enabled ? theme.text : theme.muted,
             C2D_AlignCenter, r.width - 8);
    }

private:
    C2D_TextBuf text_;
};

} // namespace poket::music
