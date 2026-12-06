#pragma once

#include <citro2d.h>
#include "poket/audio_engine.hpp"
#include "poket/navigation.hpp"
#include "poket/library_service.hpp"
#include "poket/library_view.hpp"
#include "poket/playback_controller.hpp"

namespace poket::music {

struct PlayerView {
    Screen screen = Screen::Player;
    unsigned playerFocus = 0;
    unsigned sourceFocus = 0;
    unsigned settingsFocus = 0;
    unsigned appearanceFocus = 0;
    bool invalidRoot = false;
    bool lidSeen = false;
    bool sleepBlocked = false;
    bool showExitHint = false;
    unsigned sleepEvents = 0;
    unsigned itemFocus = 0;
    unsigned trackMenuFocus = 0;
    std::optional<unsigned> playlist;
    bool history = false;
    bool pickingPlaylist = false;
    std::shared_ptr<const Track> trackOption;
    const char* message = nullptr;
};

inline unsigned itemCount(const PlayerView& view, const PlaybackController& playback) {
    if (view.screen == Screen::Queue) return playback.queue.size();
    if (view.history) return playback.data.history.size();
    if (view.playlist) return playback.data.playlists[*view.playlist].tracks.size();
    return playback.data.playlists.size();
}

class PlayerUi {
public:
    PlayerUi();
    ~PlayerUi();
    PlayerUi(const PlayerUi&) = delete;
    PlayerUi& operator=(const PlayerUi&) = delete;

    bool ready() const { return top_ && bottom_ && text_; }
    void draw(const PlayerView& view, const PlaybackSnapshot& playback, const LibraryView& library,
              const LibraryStatus& status, const CoverResult& cover, const PlaybackController& controller,
              bool saveFailed);

private:
    bool citro3d_ = false;
    bool citro2d_ = false;
    C3D_RenderTarget* top_ = nullptr;
    C3D_RenderTarget* bottom_ = nullptr;
    C2D_TextBuf text_ = nullptr;
    C2D_SpriteSheet scene_ = nullptr;
    std::unique_ptr<class CoverTexture> coverTexture_;
    std::array<float, spectrumBands> spectrumLevels_{};
    Screen scrollScreen_ = Screen::Player;
    std::string scrollTrack_;
    u64 scrollSince_ = 0;
};

} // namespace poket::music
