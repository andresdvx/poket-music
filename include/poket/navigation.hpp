#pragma once

#include <array>

namespace poket::music {

enum class Screen { Player, Sources, Settings };
enum class Action {
    None, Player, Sources, Settings, Back, OpenSettings, ToggleView,
    Up, Down, Confirm, PlayPause, SeekBack, SeekForward, Stop,
    Tone, Wav, Mp3, Vorbis, Theme, Exit
};

struct Rect {
    int x;
    int y;
    int width;
    int height;

    constexpr bool contains(int px, int py) const {
        return px >= x && py >= y && px < x + width && py < y + height;
    }
};

struct Control {
    Rect bounds;
    Action action;
    const char* label;
};

inline constexpr std::array<Control, 3> tabs{{
    {{12, 8, 96, 31}, Action::Player, "Player"},
    {{112, 8, 96, 31}, Action::Sources, "Sources"},
    {{212, 8, 96, 31}, Action::Settings, "Settings"},
}};

inline constexpr std::array<Control, 4> playerControls{{
    {{12, 88, 88, 49}, Action::SeekBack, "-5 sec"},
    {{108, 88, 104, 49}, Action::PlayPause, "Play"},
    {{220, 88, 88, 49}, Action::SeekForward, "+5 sec"},
    {{108, 150, 104, 35}, Action::Stop, "Stop"},
}};

inline constexpr std::array<Control, 4> sourceControls{{
    {{12, 52, 296, 34}, Action::Tone, "Test tone"},
    {{12, 92, 296, 34}, Action::Wav, "test.wav"},
    {{12, 132, 296, 34}, Action::Mp3, "test.mp3"},
    {{12, 172, 296, 34}, Action::Vorbis, "test.ogg"},
}};

inline constexpr std::array<Control, 2> settingsControls{{
    {{12, 62, 296, 44}, Action::Theme, "Theme"},
    {{12, 118, 296, 44}, Action::Exit, "Exit to Homebrew Launcher"},
}};

template <std::size_t Size>
constexpr Action hit(const std::array<Control, Size>& controls, int x, int y) {
    for (const auto& control : controls) {
        if (control.bounds.contains(x, y)) {
            return control.action;
        }
    }
    return Action::None;
}

constexpr Action touchAction(Screen screen, int x, int y) {
    const auto tab = hit(tabs, x, y);
    if (tab != Action::None) {
        return tab;
    }
    switch (screen) {
        case Screen::Player: return hit(playerControls, x, y);
        case Screen::Sources: return hit(sourceControls, x, y);
        case Screen::Settings: return hit(settingsControls, x, y);
    }
    return Action::None;
}

constexpr unsigned moveFocus(unsigned current, unsigned count, bool forward) {
    return (current + (forward ? 1 : count - 1)) % count;
}

} // namespace poket::music
