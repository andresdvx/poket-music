#include "poket/player_ui.hpp"
#include "graphics/cover_texture.hpp"
#include "ui/components/transport.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <new>

extern "C" {
extern const unsigned char night_scene_t3x[];
extern const unsigned int night_scene_t3x_size;
}

namespace poket::music {
namespace {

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

std::string playbackTitle(const PlaybackSnapshot& playback) {
    return playback.file ? shortened(playback.file->title, 40) : title(playback.track);
}

void coverArt(const Palette& theme, C2D_Image cover) {
    Canvas::card({21, 94, 48, 48}, 7, theme, theme.groove, theme.cover);
    if (cover.tex) {
        constexpr float scale = 42.0f / coverSide;
        C2D_DrawImageAt(cover, 24, 97, 0.5f, nullptr, scale, scale);
        return;
    }
    constexpr InkPoint record{45, 118};
    inkDisc(record, 16, theme.record, theme.ink);
    inkDisc(record, 12, theme.groove, theme.record);
    inkDisc(record, 10, theme.record, theme.ink);
    inkDisc(record, 5, tint(theme.accent, theme.text, 48), theme.accent);
}

void drawSpectrum(const Palette& theme, const std::array<float, spectrumBands>& spectrum) {
    for (unsigned i = 0; i < spectrum.size(); ++i) {
        const int height = 2 + static_cast<int>(spectrum[i] * 0.21f);
        const auto x = 26 + static_cast<int>(17 * i);
        const auto paint = height > 2 ? theme.accent : theme.line;
        brushStroke({x + 0.4f, 154.0f - height}, {x + 10.0f, 154.0f - height},
                    static_cast<float>(std::min(height, 4)), paint);
        if (height > 4) {
            brushStroke({x + 5.1f, 155.0f - height}, {x + 5.5f, 156.0f}, 8, paint);
        }
    }
}

void backdrop(C2D_Image scene, bool top, bool light) {
    if (scene.tex) {
        C2D_DrawImageAt(scene, top ? 0 : -80, 0, 0.5f);
        if (!top) {
            const auto veil = light ? C2D_Color32(242, 219, 237, 216) : C2D_Color32(25, 18, 53, 147);
            Canvas::rect({0, 0, 320, 240}, veil);
        }
    }
}

void sparkles(unsigned tick) {
    constexpr int positions[][2]{{182, 36}, {222, 58}, {265, 111}, {264, 164}, {58, 210}};
    for (unsigned i = 0; i < std::size(positions); ++i) {
        const auto x = positions[i][0];
        const auto y = positions[i][1];
        const auto phase = (tick + i * 29) % 120;
        const auto glow = 60 - std::abs(static_cast<int>(phase) - 60);
        const auto color = C2D_Color32(255, 205, 167, 40 + 3 * glow);
        const float radius = 1.1f + 0.04f * glow;
        C2D_DrawLine(x - radius, y, color, x + radius, y, color, 1, 0.5f);
        C2D_DrawLine(x, y - radius, color, x, y + radius, color, 1, 0.5f);
    }
}

void nowPlaying(const Canvas& canvas, const Palette& theme, const PlaybackSnapshot& playback,
                C2D_Image cover, PlayerDisplay display, const std::array<float, spectrumBands>& spectrum) {
    constexpr auto cream = C2D_Color32(255, 232, 206, 255);
    constexpr auto ink = C2D_Color32(34, 22, 67, 255);
    canvas.text("Poket Music", 18, 19, 0.91f, ink);
    canvas.text("Poket Music", 16, 16, 0.91f, cream);
    brushStroke({19, 46}, {130, 44}, 3.7f, ink);
    brushStroke({20, 44.5f}, {120, 43.2f}, 2.2f, C2D_Color32(216, 151, 169, 255));
    brushStroke({125, 43.1f}, {143, 42.5f}, 1.6f, C2D_Color32(216, 151, 169, 255));
    canvas.text("Now Playing", 18, 52, 0.45f, cream);

    Canvas::card({12, 74, 232, 121}, 13, theme, theme.groove, theme.panel);
    const bool error = playback.state == AudioState::Error;
    const auto accent = error ? theme.error : theme.accent;
    inkTriangle({25, 85}, {30, 81}, {33, 87}, accent);
    canvas.text(stateLabel(playback.state), 38, 79, 0.40f, accent);

    const bool hasCover = display == PlayerDisplay::Cover;
    if (hasCover) coverArt(theme, cover);
    const int x = hasCover ? 76 : 25;
    const int width = 231 - x;
    const auto track = playbackTitle(playback);
    canvas.text(track.c_str(), x, 95, 0.65f, theme.text, C2D_AlignLeft, width);
    if (error && playback.detail) {
        canvas.text(playback.detail, x, 119, 0.46f, theme.error, C2D_AlignLeft, width);
    } else if (playback.file) {
        const auto artist = shortened(playback.file->artist, 50);
        canvas.text(artist.empty() ? "Unknown artist" : artist.c_str(),
                    x, 116, 0.47f, theme.muted, C2D_AlignLeft, width);
        if (display != PlayerDisplay::Spectrum) {
            const auto album = shortened(playback.file->album, 50);
            canvas.text(album.empty() ? "Unknown album" : album.c_str(),
                        x, 133, 0.42f, theme.muted, C2D_AlignLeft, width);
            if (display == PlayerDisplay::Compact) {
                auto detail = shortened(playback.file->genre, 28);
                if (playback.file->number) {
                    if (!detail.empty()) detail += "  /  ";
                    detail += "Track " + std::to_string(playback.file->number);
                }
                if (!detail.empty()) {
                    canvas.text(detail.c_str(), x, 148, 0.39f, theme.muted, C2D_AlignLeft, width);
                }
            }
        }
    } else if (playback.track == AudioCommand::None) {
        canvas.text("Choose a song in Library", x, 116, 0.47f, theme.muted, C2D_AlignLeft, width);
    }
    if (display == PlayerDisplay::Spectrum) drawSpectrum(theme, spectrum);

    constexpr Rect progress{25, 167, 206, 7};
    int fill = 0;
    if (playback.duration) {
        fill = static_cast<int>(progress.width * std::uint64_t(std::min(playback.elapsed, playback.duration)) /
                                playback.duration);
    }
    inkMeter(progress, fill, theme);
    char times[48];
    std::snprintf(times, sizeof(times), "%u:%02u  /  %u:%02u",
                  playback.elapsed / 60, playback.elapsed % 60, playback.duration / 60, playback.duration % 60);
    canvas.text(times, 230, 173, 0.44f, theme.text, C2D_AlignRight);
}

void drawMiniPlayer(const Canvas& canvas, const Palette& theme, const PlaybackSnapshot& playback,
                    const PlaybackController& controller) {
    Canvas::card(miniPlayer, 8, theme, theme.groove, theme.panel);
    std::string caption = playbackTitle(playback);
    if (!playback.file && playback.track == AudioCommand::None) {
        const auto& last = controller.data.settings.lastPath;
        if (!last.empty()) caption = "Resume " + std::string(fileName(last));
        else if (controller.queue.current()) caption = std::string(fileName(*controller.queue.current()));
        else caption = "Open Player";
    }
    const auto label = shortened(caption, 40);
    canvas.text(label.c_str(), 22, 216, 0.45f, theme.text, C2D_AlignLeft, 161);
    for (unsigned i = 1; i < miniControls.size(); ++i) {
        transportButton(canvas, theme, miniControls[i], playback, controller, true);
    }
}

void drawLibrary(const Canvas& canvas, const Palette& theme, const LibraryView& view,
                 const LibraryStatus& status, const char* message, u64 scrollMs) {
    Canvas::card({8, 77, 304, 132}, 10, theme, theme.line, theme.background);
    for (unsigned i = 0; i < libraryTabs.size(); ++i) {
        canvas.button(libraryTabs[i], theme, i == static_cast<unsigned>(view.tab()));
    }
    std::string context;
    if (status.scanning) {
        const auto& progress = status.progress;
        context = std::string(progress.saving ? "Saving: " : "Scanning: ") +
            std::to_string(progress.tracks) + " songs / " + std::to_string(progress.folders) + " folders";
    } else if (message) context = message;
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
    canvas.text(caption.c_str(), 16, 79, 0.45f, theme.text, C2D_AlignLeft, 288);

    const auto& rows = view.rows();
    if (rows.empty()) {
        if (status.scanning) {
            canvas.text(status.progress.saving ? "Updating the music catalogue" : "Reading the music folder",
                        160, 134, 0.54f, theme.muted, C2D_AlignCenter);
        } else if (status.library && status.library->available) {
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
        Canvas::card(rect, 7, theme, focused ? theme.accent : theme.line, focused ? theme.raised : theme.panel);
        const auto hint = shortened(row.hint, 22);
        const int labelWidth = hint.empty() ? (row.track ? 241 : 270) : 172;
        if (row.track && focused) {
            canvas.scrollingTitle(row.label.c_str(), {22, rect.y, labelWidth, rect.height},
                                  0.51f, theme.accent, scrollMs);
        } else {
            const auto label = shortened(row.label, hint.empty() ? 40 : 30);
            canvas.text(label.c_str(), 22, rect.y + 4, 0.51f, focused ? theme.accent : theme.text,
                        C2D_AlignLeft, labelWidth);
        }
        if (!hint.empty()) {
            canvas.text(hint.c_str(), row.track ? 265 : 298, rect.y + 6,
                        0.42f, theme.muted, C2D_AlignRight, row.track ? 68 : 88);
        }
        if (row.track) {
            canvas.button(libraryRowOptions[i], theme, false);
        }
    }
    if (view.first()) canvas.button(libraryPages[0], theme, false);
    if (view.first() + LibraryView::pageSize < rows.size()) canvas.button(libraryPages[1], theme, false);
    if (view.focusedTrack()) canvas.button(libraryActions, theme, false);
}

std::string trackName(const PlaybackController& controller, const std::string& path) {
    if (const auto* track = controller.lookup(path)) return track->title;
    return std::string(fileName(path));
}

const char* repeatName(RepeatMode repeat) {
    switch (repeat) {
        case RepeatMode::One: return "Repeat: song";
        case RepeatMode::All: return "Repeat: queue";
        case RepeatMode::Off: return "Repeat: off";
    }
    return "Repeat";
}

void drawCollection(const Canvas& canvas, const Palette& theme, const PlayerView& view,
                    const PlaybackController& controller, bool saveFailed, u64 scrollMs) {
    const bool queue = view.screen == Screen::Queue;
    const auto count = itemCount(view, controller);
    const auto first = (view.itemFocus / LibraryView::pageSize) * LibraryView::pageSize;
    std::string context;
    if (queue) {
        canvas.button(queueControls[0], theme, controller.queue.shuffle(),
                      controller.queue.shuffle() ? "Shuffle: on" : "Shuffle: off");
        canvas.button(queueControls[1], theme, controller.queue.repeat() != RepeatMode::Off,
                      repeatName(controller.queue.repeat()));
        canvas.button(queueControls[2], theme, false, nullptr,
                      controller.queue.canMoveUpcoming(view.itemFocus, false));
        canvas.button(queueControls[3], theme, false, nullptr,
                      controller.queue.canMoveUpcoming(view.itemFocus, true));
        context = std::to_string(count) + (count == 1 ? " track in queue" : " tracks in queue");
    } else if (view.playlist) {
        for (const auto& control : playlistControls) canvas.button(control, theme, false);
        context = controller.data.playlists[*view.playlist].name;
    } else {
        if (!view.history) canvas.button(listControls[0], theme, false);
        if (!view.history && !view.pickingPlaylist && count) canvas.button(listControls[1], theme, false);
        if (!view.pickingPlaylist) canvas.button(listControls[2], theme, view.history,
                                                 view.history ? "Playlists" : "History");
        context = view.history ? "Recently played" : (view.pickingPlaylist ? "Choose a playlist" : "Playlists");
    }
    const auto caption = shortened(view.message ? view.message : (saveFailed ? "Could not save to SD" : context), 52);
    canvas.text(caption.c_str(), 12, 80, 0.44f, saveFailed ? theme.error : theme.muted, C2D_AlignLeft, 296);
    if (!count) {
        const char* empty = queue ? "Add songs from Library" : view.history ? "No playback history" :
                            view.playlist ? "This playlist is empty" : "Create a playlist";
        canvas.text(empty, 160, 134, 0.56f, theme.muted, C2D_AlignCenter);
        return;
    }
    for (unsigned i = 0; i < libraryRows.size() && first + i < count; ++i) {
        const auto index = first + i;
        const auto rect = libraryRows[i].bounds;
        const bool selected = index == view.itemFocus;
        std::string label, hint;
        if (queue) {
            label = trackName(controller, *controller.queue.path(index));
            if (index == controller.queue.cursor()) hint = "Current";
            else if (index == controller.queue.cursor() + 1) hint = "Next";
        } else if (view.history) {
            const auto& entry = controller.data.history[index];
            label = entry.title.empty() ? trackName(controller, entry.path) : entry.title;
        } else if (view.playlist) {
            label = trackName(controller, controller.data.playlists[*view.playlist].tracks[index]);
            hint = std::to_string(index + 1);
        } else {
            const auto& list = controller.data.playlists[index];
            label = list.name;
            hint = std::to_string(list.tracks.size());
        }
        Canvas::card(rect, 7, theme, selected ? theme.accent : theme.line, selected ? theme.raised : theme.panel);
        const int labelWidth = hint.empty() ? 270 : 200;
        if (queue && selected) {
            canvas.scrollingTitle(label.c_str(), {22, rect.y, labelWidth, rect.height},
                                  0.51f, theme.accent, scrollMs);
        } else {
            label = shortened(label, 48);
            canvas.text(label.c_str(), 22, rect.y + 4, 0.51f, selected ? theme.accent : theme.text,
                        C2D_AlignLeft, labelWidth);
        }
        if (!hint.empty()) {
            canvas.text(hint.c_str(), 298, rect.y + 6, 0.42f, theme.muted, C2D_AlignRight, 78);
        }
    }
    if (first) canvas.button(libraryPages[0], theme, false);
    if (first + LibraryView::pageSize < count) canvas.button(libraryPages[1], theme, false);
    if (queue) canvas.button(playQueueItem, theme, false);
    else {
        const auto page = std::to_string(first / LibraryView::pageSize + 1) + " / " +
            std::to_string((count + LibraryView::pageSize - 1) / LibraryView::pageSize);
        canvas.text(page.c_str(), 160, 190, 0.46f, theme.muted, C2D_AlignCenter);
    }
}

void drawControls(const Canvas& canvas, const Palette& theme, const PlayerView& view,
                  const PlaybackSnapshot& playback, const LibraryView& library,
                  const LibraryStatus& status, const PlaybackController& controller, bool saveFailed, u64 scrollMs) {
    canvas.button(tabs[0], theme, view.screen == Screen::Player);
    canvas.button(tabs[1], theme, view.screen == Screen::Library);
    canvas.button(tabs[2], theme, view.screen == Screen::Queue);
    canvas.button(tabs[3], theme, view.screen == Screen::Lists);
    canvas.button(tabs[4], theme, view.screen == Screen::Settings || view.screen == Screen::Appearance);
    canvas.button(tabs[5], theme, view.showExitHint);

    switch (view.screen) {
        case Screen::Player: {
            drawWheel(canvas, theme, playback, controller, !view.playerFocus);
            for (const auto& control : playbackModes) {
                transportButton(canvas, theme, control, playback, controller, false);
            }
            const bool engaged = playback.state == AudioState::Playing || playback.state == AudioState::Paused;
            const auto volume = controller.data.settings.volume;
            for (const auto& control : playerControls) {
                const bool stop = control.action == Action::Stop;
                const bool enabled = stop ? playback.state == AudioState::Loading || engaged
                                          : engaged && playback.duration;
                canvas.button(control, theme, stop && view.playerFocus != 0, nullptr, enabled);
            }
            Canvas::card({246, 160, 64, 41}, 8, theme, theme.line, theme.panel);
            canvas.text("Volume", 278, 162, 0.37f, theme.muted, C2D_AlignCenter);
            const auto level = std::to_string(volume) + "%";
            canvas.text(level.c_str(), 278, 174, 0.48f, theme.text, C2D_AlignCenter);
            inkMeter({255, 193, 46, 5}, static_cast<int>(46 * volume / 100), theme);
            canvas.text(saveFailed ? "Could not save to SD" : "X  Play / Pause     L / R  Track     SELECT  Display",
                        160, 224, 0.40f, saveFailed ? theme.error : theme.muted, C2D_AlignCenter);
            break;
        }
        case Screen::Library:
            drawLibrary(canvas, theme, library, status, view.message, scrollMs);
            break;
        case Screen::Queue:
        case Screen::Lists:
            drawCollection(canvas, theme, view, controller, saveFailed, scrollMs);
            break;
        case Screen::TrackMenu:
            for (unsigned i = 0; i < trackControls.size(); ++i) {
                if (view.trackOption || trackControls[i].action == Action::Search) {
                    canvas.button(trackControls[i], theme, i == view.trackMenuFocus);
                }
            }
            if (view.trackOption) {
                const auto name = shortened(view.trackOption->title, 50);
                canvas.text(name.c_str(), 160, 214, 0.43f, theme.muted, C2D_AlignCenter, 296);
            }
            break;
        case Screen::Sources:
            for (unsigned index = 0; index < sourceControls.size(); ++index) {
                const auto& control = sourceControls[index];
                const bool focused = index == view.sourceFocus;
                Canvas::card(control.bounds, 9, theme, focused ? theme.accent : theme.line,
                             focused ? theme.raised : theme.panel);
                canvas.text(control.label, 25, control.bounds.y + 8, 0.55f,
                            focused ? theme.accent : theme.text);
                canvas.text(index == 0 ? "PCM" : "/Music/", 294, control.bounds.y + 9,
                            0.44f, theme.muted, C2D_AlignRight);
            }
            canvas.text("A  Play     B  Back", 160, 214, 0.43f, theme.muted, C2D_AlignCenter);
            break;
        case Screen::Settings: {
            for (unsigned i = 0; i < settingsControls.size(); ++i) {
                const auto& control = settingsControls[i];
                const char* label = nullptr;
                if (control.action == Action::LidPlayback) {
                    label = controller.data.settings.playWithLidClosed ? "Play with lid closed: on"
                        : "Play with lid closed: off";
                }
                canvas.button(control, theme, view.settingsFocus == i, label);
            }
            char status[80];
            std::snprintf(status, sizeof(status), "Poket Music " POKET_MUSIC_VERSION " | APT: %s | Lid: %s | Sleep: %u",
                          view.sleepBlocked ? "awake" : "normal", view.lidSeen ? "seen" : "--", view.sleepEvents);
            canvas.text(view.invalidRoot ? "Enter a path starting with sdmc:/" :
                        saveFailed ? "Could not save to SD" : status,
                        160, 220, 0.44f, view.invalidRoot || saveFailed ? theme.error : theme.muted,
                        C2D_AlignCenter, 296);
            break;
        }
        case Screen::Appearance: {
            const auto& settings = controller.data.settings;
            const std::array<const char*, 3> labels{
                settings.lightTheme ? "Theme: Daylight" : "Theme: Graphite",
                accentLabel(settings.accent), displayLabel(settings.display)
            };
            for (unsigned i = 0; i < appearanceControls.size(); ++i) {
                canvas.button(appearanceControls[i], theme, view.appearanceFocus == i, labels[i]);
            }
            canvas.text(saveFailed ? "Could not save to SD" : "A  Change     B  Back", 160, 218,
                        0.45f, saveFailed ? theme.error : theme.muted, C2D_AlignCenter);
            break;
        }
    }
    if (hasMiniPlayer(view.screen)) drawMiniPlayer(canvas, theme, playback, controller);
}

} // namespace

PlayerUi::PlayerUi() {
    citro3d_ = C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    if (!citro3d_) {
        return;
    }
    // Citro2D shares one vertex budget across both screens and counts each glyph.
    citro2d_ = C2D_Init(2048);
    if (!citro2d_) {
        return;
    }
    C2D_Prepare();
    top_ = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    bottom_ = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    text_ = C2D_TextBufNew(320);
    coverTexture_.reset(new (std::nothrow) CoverTexture);
    scene_ = C2D_SpriteSheetLoadFromMem(night_scene_t3x, night_scene_t3x_size);
}

PlayerUi::~PlayerUi() {
    if (citro3d_) {
        C3D_FrameSync();
    }
    if (text_) {
        C2D_TextBufDelete(text_);
    }
    coverTexture_.reset();
    if (scene_) C2D_SpriteSheetFree(scene_);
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
                    const LibraryStatus& status, const CoverResult& cover, const PlaybackController& controller,
                    bool saveFailed) {
    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) {
        return;
    }
    const Canvas canvas(text_);
    std::string_view selected;
    if (view.screen == Screen::Library) {
        if (const auto* track = library.focusedTrack()) selected = track->path;
    } else if (view.screen == Screen::Queue) {
        if (const auto* path = controller.queue.path(view.itemFocus)) selected = *path;
    }
    const auto tick = svcGetSystemTick();
    if (scrollScreen_ != view.screen || scrollTrack_ != selected) {
        scrollScreen_ = view.screen;
        scrollTrack_ = selected;
        scrollSince_ = tick;
    }
    const auto scrollMs = (tick - scrollSince_) / (SYSCLOCK_ARM11 / 1000);
    const auto& settings = controller.data.settings;
    const auto theme = palette(settings.lightTheme, settings.accent);
    const auto scene = scene_ ? C2D_SpriteSheetGetImage(scene_, 0) : C2D_Image{};
    C2D_Image texture{};
    if (settings.display == PlayerDisplay::Cover && coverTexture_ && cover.track == playback.file) {
        texture = coverTexture_->update(cover.pixels);
    }
    if (settings.display == PlayerDisplay::Spectrum && playback.state == AudioState::Playing) {
        for (unsigned i = 0; i < spectrumBands; ++i) {
            spectrumLevels_[i] += (playback.spectrum[i] - spectrumLevels_[i]) * 0.35f;
        }
    } else {
        spectrumLevels_ = {};
    }

    C2D_TargetClear(top_, theme.background);
    C2D_SceneBegin(top_);
    backdrop(scene, true, settings.lightTheme);
    sparkles(static_cast<unsigned>((osGetTime() / 30) % 120));
    nowPlaying(canvas, theme, playback, texture, settings.display, spectrumLevels_);
    if (view.showExitHint) {
        Canvas::card({12, 202, 232, 26}, 8, theme, theme.accent, theme.panel);
        canvas.text("Use Exit to close Poket Music", 128, 207, 0.47f, theme.text, C2D_AlignCenter);
    }

    C2D_TargetClear(bottom_, theme.background);
    C2D_SceneBegin(bottom_);
    backdrop(scene, false, settings.lightTheme);
    drawControls(canvas, theme, view, playback, library, status, controller, saveFailed, scrollMs);
    C3D_FrameEnd(0);
}

} // namespace poket::music
