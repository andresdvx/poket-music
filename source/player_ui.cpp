#include "poket/player_ui.hpp"

#include <algorithm>
#include <cstdio>

namespace poket::music {
namespace {

constexpr u32 rgb(unsigned value) {
    return C2D_Color32((value >> 16) & 255, (value >> 8) & 255, value & 255, 255);
}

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
};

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

std::string shortened(std::string_view text, unsigned limit) {
    if (text.size() <= limit) return std::string(text);
    std::size_t end = limit;
    while (end && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80) --end;
    return std::string(text.substr(0, end)) + "...";
}

const char* title(AudioCommand track) {
    switch (track) {
        case AudioCommand::Tone: return "Test tone";
        case AudioCommand::Wav: return "test.wav";
        case AudioCommand::Mp3: return "test.mp3";
        case AudioCommand::Vorbis: return "test.ogg";
        default: return "No track selected";
    }
}

const char* stateLabel(AudioState state) {
    switch (state) {
        case AudioState::Idle: return "Ready";
        case AudioState::Loading: return "Loading";
        case AudioState::Playing: return "Playing";
        case AudioState::Paused: return "Paused";
        case AudioState::Stopped: return "Stopped";
        case AudioState::Error: return "Playback error";
    }
    return "";
}

void timeLabel(const Canvas& canvas, unsigned seconds, float x, u32 color, u32 align) {
    char time[24];
    std::snprintf(time, sizeof(time), "%u:%02u", seconds / 60, seconds % 60);
    canvas.text(time, x, 211, 0.48f, color, align);
}

void coverArt(const Palette& theme) {
    Canvas::rect({20, 62, 124, 124}, theme.cover);
    Canvas::rect({20, 62, 124, 3}, theme.accent);
    constexpr float x = 82;
    constexpr float y = 124;
    C2D_DrawCircleSolid(x, y, 0.5f, 47, theme.record);
    for (float radius : {39.0f, 32.0f, 25.0f}) {
        C2D_DrawCircleSolid(x, y, 0.5f, radius, theme.groove);
        C2D_DrawCircleSolid(x, y, 0.5f, radius - 1, theme.record);
    }
    C2D_DrawCircleSolid(x, y, 0.5f, 15, theme.accent);
    C2D_DrawCircleSolid(x, y, 0.5f, 3, theme.record);
}

void nowPlaying(const Canvas& canvas, const Palette& theme, const PlaybackSnapshot& playback,
                C3D_Tex* cover) {
    canvas.text("Poket Music", 20, 13, 0.72f, theme.text);
    canvas.text("Now Playing", 380, 17, 0.50f, theme.muted, C2D_AlignRight);
    Canvas::rect({20, 45, 360, 1}, theme.line);
    if (cover) {
        static const Tex3DS_SubTexture full{coverSide, coverSide, 0, 1, 1, 0};
        constexpr float scale = 124.0f / coverSide;
        C2D_DrawImageAt({cover, &full}, 20, 62, 0.5f, nullptr, scale, scale);
    } else {
        coverArt(theme);
    }

    const bool error = playback.state == AudioState::Error;
    const bool engaged = playback.state == AudioState::Playing || playback.state == AudioState::Paused;
    Canvas::rect({164, 63, 216, 23}, theme.panel);
    canvas.text(stateLabel(playback.state), 173, 66, 0.50f,
                error ? theme.error : (engaged ? theme.accent : theme.muted));
    const auto trackTitle = playback.file ? shortened(playback.file->title, 36) : title(playback.track);
    canvas.text(trackTitle.c_str(), 164, 94, 0.76f, theme.text, C2D_AlignLeft, 216);
    if (error && playback.detail) {
        canvas.text(playback.detail, 164, 127, 0.43f, error ? theme.error : theme.muted);
    } else if (playback.track != AudioCommand::None) {
        const auto artist = playback.file && !playback.file->artist.empty()
            ? shortened(playback.file->artist, 47) : "Unknown artist";
        const auto album = playback.file && !playback.file->album.empty()
            ? shortened(playback.file->album, 47) : "Unknown album";
        canvas.text(artist.c_str(), 164, 128, 0.50f, theme.text, C2D_AlignLeft, 216);
        canvas.text(album.c_str(), 164, 150, 0.48f, theme.muted, C2D_AlignLeft, 216);
        if (playback.file) {
            auto detail = shortened(playback.file->genre, 28);
            if (playback.file->number) {
                if (!detail.empty()) detail += "  /  ";
                detail += "Track " + std::to_string(playback.file->number);
            }
            if (!detail.empty()) {
                canvas.text(detail.c_str(), 164, 172, 0.42f, theme.muted, C2D_AlignLeft, 216);
            }
        }
    } else {
        canvas.text("Choose a source to play.", 164, 128, 0.48f, theme.muted);
    }

    Canvas::rect({20, 200, 360, 5}, theme.line);
    if (playback.duration) {
        const auto fill = static_cast<int>(360ULL * std::min(playback.elapsed, playback.duration) /
                                           playback.duration);
        if (fill > 0) {
            Canvas::rect({20, 200, fill, 5}, theme.accent);
        }
    }
    timeLabel(canvas, playback.elapsed, 20, theme.text, C2D_AlignLeft);
    timeLabel(canvas, playback.duration, 380, theme.muted, C2D_AlignRight);
}

void drawLibrary(const Canvas& canvas, const Palette& theme, const LibraryView& view,
                 const LibraryStatus& status) {
    for (unsigned i = 0; i < libraryTabs.size(); ++i) {
        canvas.button(libraryTabs[i], theme, i == static_cast<unsigned>(view.tab()));
    }
    std::string context;
    if (status.scanning) context = "Scanning music...";
    else if (!status.library) context = "Library service unavailable";
    else if (!status.library->available) context = "Music folder could not be opened";
    else if (status.library->limited) context = "Scan limit reached";
    else if (!status.rootSaved) context = "Music folder could not be saved";
    else if (!status.library->cacheSaved) context = "Library cache could not be saved";
    else if (view.tab() == LibraryTab::Folders) context = view.folder();
    else if (view.tab() == LibraryTab::Search) context = "Search: " + view.query();
    else if (!view.group().empty()) context = view.group();
    else context = std::to_string(status.library->tracks.size()) + " songs";
    const auto caption = shortened(context, 60);
    canvas.text(caption.c_str(), 12, 79, 0.42f, theme.muted, C2D_AlignLeft, 296);

    const auto& rows = view.rows();
    if (rows.empty()) {
        if (!status.scanning && status.library && status.library->available) {
            canvas.text(view.tab() == LibraryTab::Search ? "No matching songs" : "No music here",
                        160, 134, 0.58f, theme.muted, C2D_AlignCenter);
        }
        return;
    }
    for (unsigned i = 0; i < libraryRows.size() && view.first() + i < rows.size(); ++i) {
        const auto index = view.first() + i;
        const auto& row = rows[index];
        const auto rect = libraryRows[i].bounds;
        const bool focused = index == view.focus();
        Canvas::rect(rect, focused ? theme.raised : theme.panel);
        if (focused) Canvas::rect({rect.x, rect.y, 3, rect.height}, theme.accent);
        const auto label = shortened(row.label, 52);
        const auto hint = shortened(row.hint, 22);
        canvas.text(label.c_str(), 22, rect.y + 4, 0.51f, focused ? theme.accent : theme.text,
                    C2D_AlignLeft, hint.empty() ? 270 : 175);
        if (!hint.empty()) {
            canvas.text(hint.c_str(), 298, rect.y + 6, 0.42f, theme.muted, C2D_AlignRight, 88);
        }
    }
    if (view.first()) canvas.button(libraryPages[0], theme, false);
    if (view.first() + LibraryView::pageSize < rows.size()) canvas.button(libraryPages[1], theme, false);
    const auto page = std::to_string(view.first() / LibraryView::pageSize + 1) + " / " +
        std::to_string((rows.size() + LibraryView::pageSize - 1) / LibraryView::pageSize);
    canvas.text(page.c_str(), 160, 215, 0.48f, theme.muted, C2D_AlignCenter);
}

void drawControls(const Canvas& canvas, const Palette& theme, const PlayerView& view,
                  const PlaybackSnapshot& playback, const LibraryView& library,
                  const LibraryStatus& status) {
    canvas.button(tabs[0], theme, view.screen == Screen::Player);
    canvas.button(tabs[1], theme, view.screen == Screen::Library);
    canvas.button(tabs[2], theme, view.screen == Screen::Settings);

    switch (view.screen) {
        case Screen::Player: {
            const bool playing = playback.state == AudioState::Playing;
            canvas.text("Transport", 12, 57, 0.58f, theme.text);
            canvas.button(playerControls[0], theme, false);
            canvas.button(playerControls[1], theme, view.playerFocus == 0, playing ? "Pause" : "Play");
            canvas.button(playerControls[2], theme, false);
            canvas.button(playerControls[3], theme, view.playerFocus == 1);
            canvas.text("X  Play / Pause     L / R  Seek     Y  Library",
                        160, 214, 0.43f, theme.muted, C2D_AlignCenter);
            break;
        }
        case Screen::Library:
            drawLibrary(canvas, theme, library, status);
            break;
        case Screen::Sources:
            for (unsigned index = 0; index < sourceControls.size(); ++index) {
                const auto& control = sourceControls[index];
                const bool focused = index == view.sourceFocus;
                Canvas::rect(control.bounds, focused ? theme.raised : theme.panel);
                if (focused) {
                    Canvas::rect({12, control.bounds.y, 3, control.bounds.height}, theme.accent);
                }
                canvas.text(control.label, 25, control.bounds.y + 8, 0.55f,
                            focused ? theme.accent : theme.text);
                canvas.text(index == 0 ? "PCM" : "/Music/", 294, control.bounds.y + 9,
                            0.44f, theme.muted, C2D_AlignRight);
            }
            canvas.text("A  Play     B  Back", 160, 214, 0.43f, theme.muted, C2D_AlignCenter);
            break;
        case Screen::Settings:
            for (unsigned i = 0; i < settingsControls.size(); ++i) {
                canvas.button(settingsControls[i], theme, view.settingsFocus == i,
                              i == 0 ? (view.lightTheme ? "Theme: Daylight" : "Theme: Graphite") : nullptr);
            }
            canvas.text(view.invalidRoot ? "Enter a path starting with sdmc:/" : "Poket Music 0.0.1",
                        160, 220, 0.44f, view.invalidRoot ? theme.error : theme.muted, C2D_AlignCenter);
            break;
    }
}

} // namespace

PlayerUi::PlayerUi() {
    citro3d_ = C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    if (!citro3d_) {
        return;
    }
    citro2d_ = C2D_Init(512);
    if (!citro2d_) {
        return;
    }
    C2D_Prepare();
    top_ = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    bottom_ = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    text_ = C2D_TextBufNew(768);
}

PlayerUi::~PlayerUi() {
    if (citro3d_) {
        C3D_FrameSync();
    }
    if (text_) {
        C2D_TextBufDelete(text_);
    }
    if (coverReady_) C3D_TexDelete(&coverTexture_);
    if (top_) {
        C3D_RenderTargetDelete(top_);
    }
    if (bottom_) {
        C3D_RenderTargetDelete(bottom_);
    }
    if (citro2d_) {
        C2D_Fini();
    }
    if (citro3d_) {
        C3D_Fini();
    }
}

void PlayerUi::draw(const PlayerView& view, const PlaybackSnapshot& playback, const LibraryView& library,
                    const LibraryStatus& status, const CoverResult& cover) {
    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) {
        return;
    }
    C2D_TextBufClear(text_);
    const Canvas canvas(text_);
    const auto& theme = view.lightTheme ? daylight : graphite;
    const auto pixels = cover.track == playback.file ? cover.pixels : nullptr;
    if (pixels && pixels != uploaded_) {
        if (!coverReady_) {
            coverReady_ = C3D_TexInit(&coverTexture_, coverSide, coverSide, GPU_RGB565);
            if (coverReady_) C3D_TexSetFilter(&coverTexture_, GPU_LINEAR, GPU_LINEAR);
        }
        if (coverReady_) {
            // PICA200 stores each 8x8 tile in Morton order.
            auto* tiled = static_cast<std::uint16_t*>(coverTexture_.data);
            for (unsigned y = 0; y < coverSide; ++y) {
                for (unsigned x = 0; x < coverSide; ++x) {
                    const unsigned within = (x & 1) | ((y & 1) << 1) | ((x & 2) << 1) |
                        ((y & 2) << 2) | ((x & 4) << 2) | ((y & 4) << 3);
                    tiled[((y / 8) * (coverSide / 8) + x / 8) * 64 + within] = (*pixels)[y * coverSide + x];
                }
            }
            C3D_TexFlush(&coverTexture_);
            uploaded_ = pixels;
        }
    }

    C2D_TargetClear(top_, theme.background);
    C2D_SceneBegin(top_);
    nowPlaying(canvas, theme, playback, pixels && pixels == uploaded_ ? &coverTexture_ : nullptr);

    C2D_TargetClear(bottom_, theme.background);
    C2D_SceneBegin(bottom_);
    drawControls(canvas, theme, view, playback, library, status);
    C3D_FrameEnd(0);
}

} // namespace poket::music
