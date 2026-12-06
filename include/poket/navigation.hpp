#pragma once

#include <array>

namespace poket::music {

enum class Screen { Player, Library, Queue, Lists, TrackMenu, Sources, Settings, Appearance };
enum class Action {
    None, Player, Library, Sources, Settings, Back, OpenSettings, ToggleView,
    Up, Down, Confirm, PlayPause, SeekBack, SeekForward, Stop,
    Tone, Wav, Mp3, Vorbis, Theme, MusicFolder, Rescan, Exit,
    Songs, Artists, Albums, Folders, Search, PreviousPage, NextPage, PreviousTab, NextTab,
    Row0, Row1, Row2, Row3, Queue, Lists, TrackMenu, PreviousTrack, NextTrack,
    Shuffle, Repeat, VolumeDown, VolumeUp, NewList, RenameList, ListPlayback,
    RemoveEntry, MoveEntryUp, MoveEntryDown, History, AddQueue, AddList, PlayTrack,
    Options0, Options1, Options2, Options3, Appearance, Accent, Display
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

inline constexpr std::array<Control, 5> tabs{{
    {{12, 8, 57, 31}, Action::Player, "Player"},
    {{72, 8, 57, 31}, Action::Library, "Library"},
    {{132, 8, 57, 31}, Action::Queue, "Queue"},
    {{192, 8, 57, 31}, Action::Lists, "Lists"},
    {{252, 8, 56, 31}, Action::Settings, "Settings"},
}};

inline constexpr std::array<Control, 8> playerControls{{
    {{12, 88, 88, 49}, Action::SeekBack, "-5 sec"},
    {{108, 88, 104, 49}, Action::PlayPause, "Play"},
    {{220, 88, 88, 49}, Action::SeekForward, "+5 sec"},
    {{108, 150, 104, 35}, Action::Stop, "Stop"},
    {{12, 49, 141, 29}, Action::PreviousTrack, "Previous track"},
    {{167, 49, 141, 29}, Action::NextTrack, "Next track"},
    {{12, 150, 88, 35}, Action::VolumeDown, "Vol -"},
    {{220, 150, 88, 35}, Action::VolumeUp, "Vol +"},
}};

inline constexpr std::array<Control, 4> sourceControls{{
    {{12, 52, 296, 34}, Action::Tone, "Test tone"},
    {{12, 92, 296, 34}, Action::Wav, "test.wav"},
    {{12, 132, 296, 34}, Action::Mp3, "test.mp3"},
    {{12, 172, 296, 34}, Action::Vorbis, "test.ogg"},
}};

inline constexpr std::array<Control, 5> settingsControls{{
    {{12, 49, 296, 30}, Action::Appearance, "Appearance"},
    {{12, 83, 296, 30}, Action::MusicFolder, "Music folder"},
    {{12, 117, 296, 30}, Action::Rescan, "Refresh library"},
    {{12, 151, 296, 30}, Action::Sources, "Test sources"},
    {{12, 185, 296, 30}, Action::Exit, "Exit to Homebrew Launcher"},
}};

inline constexpr std::array<Control, 3> appearanceControls{{
    {{12, 61, 296, 38}, Action::Theme, "Theme"},
    {{12, 112, 296, 38}, Action::Accent, "Accent"},
    {{12, 163, 296, 38}, Action::Display, "Display"},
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

inline constexpr Control libraryActions{{100, 211, 120, 25}, Action::TrackMenu, "Track options"};
inline constexpr std::array<Control, 4> libraryRowOptions{{
    {{274, 98, 34, 25}, Action::Options0, "+"},
    {{274, 126, 34, 25}, Action::Options1, "+"},
    {{274, 154, 34, 25}, Action::Options2, "+"},
    {{274, 182, 34, 25}, Action::Options3, "+"},
}};

inline constexpr std::array<Control, 2> queueControls{{
    {{12, 46, 145, 30}, Action::Shuffle, "Shuffle"},
    {{163, 46, 145, 30}, Action::Repeat, "Repeat"},
}};

inline constexpr std::array<Control, 3> listControls{{
    {{12, 46, 95, 30}, Action::NewList, "New"},
    {{112, 46, 95, 30}, Action::RenameList, "Rename"},
    {{212, 46, 96, 30}, Action::History, "History"},
}};

inline constexpr std::array<Control, 4> playlistControls{{
    {{12, 46, 70, 30}, Action::ListPlayback, "Play"},
    {{87, 46, 70, 30}, Action::RemoveEntry, "Remove"},
    {{162, 46, 70, 30}, Action::MoveEntryUp, "Move up"},
    {{237, 46, 71, 30}, Action::MoveEntryDown, "Move down"},
}};

inline constexpr std::array<Control, 4> trackControls{{
    {{12, 52, 296, 34}, Action::PlayTrack, "Play from library"},
    {{12, 92, 296, 34}, Action::AddQueue, "Add to queue"},
    {{12, 132, 296, 34}, Action::AddList, "Add to playlist"},
    {{12, 172, 296, 34}, Action::Search, "Search library"},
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

constexpr Action touchAction(Screen screen, int x, int y, bool editingPlaylist = false) {
    const auto tab = hit(tabs, x, y);
    if (tab != Action::None) {
        return tab;
    }
    switch (screen) {
        case Screen::Player: return hit(playerControls, x, y);
        case Screen::Library: {
            const auto tabAction = hit(libraryTabs, x, y);
            if (tabAction != Action::None) return tabAction;
            const auto options = hit(libraryRowOptions, x, y);
            if (options != Action::None) return options;
            const auto rowAction = hit(libraryRows, x, y);
            if (rowAction != Action::None) return rowAction;
            if (libraryActions.bounds.contains(x, y)) return libraryActions.action;
            return hit(libraryPages, x, y);
        }
        case Screen::Queue:
        case Screen::Lists: {
            const auto action = screen == Screen::Queue ? hit(queueControls, x, y)
                : editingPlaylist ? hit(playlistControls, x, y) : hit(listControls, x, y);
            if (action != Action::None) return action;
            const auto row = hit(libraryRows, x, y);
            return row == Action::None ? hit(libraryPages, x, y) : row;
        }
        case Screen::TrackMenu: return hit(trackControls, x, y);
        case Screen::Sources: return hit(sourceControls, x, y);
        case Screen::Settings: return hit(settingsControls, x, y);
        case Screen::Appearance: return hit(appearanceControls, x, y);
    }
    return Action::None;
}

constexpr unsigned moveFocus(unsigned current, unsigned count, bool forward) {
    return (current + (forward ? 1 : count - 1)) % count;
}

} // namespace poket::music
