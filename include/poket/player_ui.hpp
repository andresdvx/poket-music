#pragma once

#include <citro2d.h>
#include "poket/audio_engine.hpp"
#include "poket/navigation.hpp"
#include "poket/library_service.hpp"
#include "poket/library_view.hpp"

namespace poket::music {

struct PlayerView {
    Screen screen = Screen::Player;
    unsigned playerFocus = 0;
    unsigned sourceFocus = 0;
    unsigned settingsFocus = 0;
    bool lightTheme = false;
    bool invalidRoot = false;
};

class PlayerUi {
public:
    PlayerUi();
    ~PlayerUi();
    PlayerUi(const PlayerUi&) = delete;
    PlayerUi& operator=(const PlayerUi&) = delete;

    bool ready() const { return top_ && bottom_ && text_; }
    void draw(const PlayerView& view, const PlaybackSnapshot& playback, const LibraryView& library,
              const LibraryStatus& status, const CoverResult& cover);

private:
    bool citro3d_ = false;
    bool citro2d_ = false;
    C3D_RenderTarget* top_ = nullptr;
    C3D_RenderTarget* bottom_ = nullptr;
    C2D_TextBuf text_ = nullptr;
    C3D_Tex coverTexture_{};
    bool coverReady_ = false;
    std::shared_ptr<const CoverPixels> uploaded_;
};

} // namespace poket::music
