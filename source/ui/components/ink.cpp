#include "ink.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace poket::music {
namespace {

void paint(InkPoint a, InkPoint b, InkPoint c, u32 first, u32 second, u32 third) {
    C2D_DrawTriangle(a.x, a.y, first, b.x, b.y, second, c.x, c.y, third, 0.5f);
}

void cutout(Rect r, int cut, u32 surface, u32 shade) {
    const float x = r.x, y = r.y, right = x + r.width, bottom = y + r.height;
    const std::array<InkPoint, 10> edge{{
        {x + cut, y + 1}, {x + r.width * 0.39f, y}, {right - cut, y + 1},
        {right - 1, y + cut - 1}, {right, bottom - cut - 1}, {right - cut + 1, bottom - 1},
        {x + r.width * 0.56f, bottom}, {x + cut - 1, bottom - 1},
        {x, bottom - cut}, {x + 1, y + cut},
    }};
    const InkPoint center{x + r.width / 2.0f, y + r.height / 2.0f};
    const auto middle = tint(surface, shade, 128);
    for (std::size_t i = 0; i < edge.size(); ++i) {
        const auto a = edge[i];
        const auto b = edge[(i + 1) % edge.size()];
        const auto at = tint(surface, shade, static_cast<unsigned>(256 * (a.y - y) / r.height));
        const auto bt = tint(surface, shade, static_cast<unsigned>(256 * (b.y - y) / r.height));
        paint(center, a, b, middle, at, bt);
    }
}

} // namespace

u32 tint(u32 base, u32 pigment, unsigned amount) {
    const auto channel = [=](unsigned shift) {
        return ((((base >> shift) & 255) * (256 - amount) +
                 ((pigment >> shift) & 255) * amount) >> 8) << shift;
    };
    return channel(0) | channel(8) | channel(16) | channel(24);
}

void inkTriangle(InkPoint a, InkPoint b, InkPoint c, u32 color) {
    paint(a, b, c, color, color, color);
}

void brushStroke(InkPoint start, InkPoint end, float width, u32 color) {
    const float dx = end.x - start.x, dy = end.y - start.y;
    const float size = std::sqrt(dx * dx + dy * dy);
    if (size == 0) return;
    const float nx = -dy * width / size, ny = dx * width / size;
    const InkPoint a{start.x + nx * 0.22f, start.y + ny * 0.22f};
    const InkPoint b{start.x - nx * 0.59f, start.y - ny * 0.59f};
    const InkPoint c{end.x + nx * 0.51f, end.y + ny * 0.51f};
    const InkPoint d{end.x - nx * 0.29f, end.y - ny * 0.29f};
    inkTriangle(a, b, c, color);
    inkTriangle(b, d, c, color);
}

void inkPanel(Rect r, int cut, const Palette& theme, u32 rim, u32 fill) {
    cutout(r, cut, theme.ink, theme.ink);
    const auto highlight = tint(fill, rim, 56);
    cutout({r.x + 2, r.y + 2, r.width - 4, r.height - 5}, cut - 1,
           highlight, tint(fill, theme.ink, 28));
    const float x = r.x + cut + 1, y = r.y + 2.7f;
    brushStroke({x, y}, {x + std::min(31, r.width / 3), y + 0.5f}, 1.4f, rim);
    const float right = r.x + r.width - cut - 1, bottom = r.y + r.height - 4.5f;
    brushStroke({right - std::min(18, r.width / 4), bottom + 1}, {right, bottom}, 1.1f,
                tint(fill, theme.ink, 106));
}

void inkMeter(Rect r, int fill, const Palette& theme) {
    const float x = r.x, y = r.y, end = x + r.width;
    const float strokeWidth = r.height;
    brushStroke({x, y + 0.5f}, {end, y}, strokeWidth, theme.ink);
    brushStroke({x + 1, y}, {end - 1, y}, strokeWidth * 0.46f, theme.line);
    if (fill > 0) {
        brushStroke({x, y + 0.25f}, {x + fill, y}, strokeWidth * 0.48f, theme.accent);
    }
}

void inkDisc(InkPoint center, float radius, u32 highlight, u32 shade) {
    constexpr unsigned segments = 32;
    static const auto edge = [] {
        std::array<InkPoint, segments> points{};
        for (unsigned i = 0; i < segments; ++i) {
            const float angle = i * (6.2831853f / segments);
            const float tooth = 1.0f - ((i * 13 + i / 3) % 7) * 0.006f;
            points[i] = {std::cos(angle) * tooth, std::sin(angle) * tooth};
        }
        return points;
    }();
    const auto middle = tint(highlight, shade, 128);
    for (unsigned i = 0; i < segments; ++i) {
        const auto a = edge[i];
        const auto b = edge[(i + 1) % segments];
        paint(center, {center.x + a.x * radius, center.y + a.y * radius},
              {center.x + b.x * radius, center.y + b.y * radius}, middle,
              tint(highlight, shade, static_cast<unsigned>((a.y + 1) * 128)),
              tint(highlight, shade, static_cast<unsigned>((b.y + 1) * 128)));
    }
}

} // namespace poket::music
