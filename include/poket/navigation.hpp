#pragma once

#include <array>

namespace poket::music {

enum class Screen { Player, Library, Sources, Settings };
enum class Action {
    None, Player, Library, Sources, Settings, Back, OpenSettings, ToggleView,
    Up, Down, Confirm, PlayPause, SeekBack, SeekForward, Stop,
    Tone, Wav, Mp3, Vorbis, Theme, MusicFolder, Rescan, Exit,
    Songs, Artists, Albums, Folders, Search, PreviousPage, NextPage, PreviousTab, NextTab,
    Row0, Row1, Row2, Row3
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
    {{112, 8, 96, 31}, Action::Library, "Library"},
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

inline constexpr std::array<Control, 5> settingsControls{{
    {{12, 49, 296, 30}, Action::Theme, "Theme"},
    {{12, 83, 296, 30}, Action::MusicFolder, "Music folder"},
    {{12, 117, 296, 30}, Action::Rescan, "Refresh library"},
    {{12, 151, 296, 30}, Action::Sources, "Test sources"},
    {{12, 185, 296, 30}, Action::Exit, "Exit to Homebrew Launcher"},
}};

inline constexpr std::array<Control, 5> libraryTabs{{
    {{12, 46, 57, 29}, Action::Songs, "Songs"},
    {{72, 46, 57, 29}, Action::Artists, "Artists"},
    {{132, 46, 57, 29}, Action::Albums, "Albums"},
    {{192, 46, 57, 29}, Action::Folders, "Folders"},
    {{252, 46, 56, 29}, Action::Search, "Search"},
}};

inline constexpr std::array<Control, 4> libraryRows{{
    {{12, 98, 296, 25}, Action::Row0, ""},
    {{12, 126, 296, 25}, Action::Row1, ""},
    {{12, 154, 296, 25}, Action::Row2, ""},
    {{12, 182, 296, 25}, Action::Row3, ""},
}};

inline constexpr std::array<Control, 2> libraryPages{{
    {{12, 211, 72, 25}, Action::PreviousPage, "Previous"},
    {{236, 211, 72, 25}, Action::NextPage, "Next"},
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
        case Screen::Library: {
            const auto tabAction = hit(libraryTabs, x, y);
            if (tabAction != Action::None) return tabAction;
            const auto rowAction = hit(libraryRows, x, y);
            return rowAction != Action::None ? rowAction : hit(libraryPages, x, y);
        }
        case Screen::Sources: return hit(sourceControls, x, y);
        case Screen::Settings: return hit(settingsControls, x, y);
    }
    return Action::None;
}

constexpr unsigned moveFocus(unsigned current, unsigned count, bool forward) {
    return (current + (forward ? 1 : count - 1)) % count;
}

} // namespace poket::music
