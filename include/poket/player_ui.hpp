#pragma once

#include <citro2d.h>
#include "poket/audio_engine.hpp"
#include "poket/navigation.hpp"

namespace poket::music {

struct PlayerView {
    Screen screen = Screen::Player;
    unsigned playerFocus = 0;
    unsigned sourceFocus = 0;
    unsigned settingsFocus = 0;
    bool lightTheme = false;
};

class PlayerUi {
public:
    PlayerUi();
    ~PlayerUi();
    PlayerUi(const PlayerUi&) = delete;
    PlayerUi& operator=(const PlayerUi&) = delete;

    bool ready() const { return top_ && bottom_ && text_; }
    void draw(const PlayerView& view, const PlaybackSnapshot& playback);

private:
    bool citro3d_ = false;
    bool citro2d_ = false;
    C3D_RenderTarget* top_ = nullptr;
    C3D_RenderTarget* bottom_ = nullptr;
    C2D_TextBuf text_ = nullptr;
};

} // namespace poket::music
