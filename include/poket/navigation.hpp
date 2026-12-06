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
    Options0, Options1, Options2, Options3, Appearance, Accent, Display, LidPlayback,
    AddNext, PlayQueueItem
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

inline constexpr std::array<Control, 6> tabs{{
    {{12, 8, 46, 31}, Action::Player, "Player"},
    {{62, 8, 52, 31}, Action::Library, "Library"},
    {{118, 8, 46, 31}, Action::Queue, "Queue"},
    {{168, 8, 40, 31}, Action::Lists, "Lists"},
    {{212, 8, 52, 31}, Action::Settings, "Settings"},
    {{272, 8, 36, 31}, Action::Exit, "Exit"},
}};

inline constexpr std::array<Control, 2> playbackModes{{
    {{10, 62, 64, 43}, Action::Shuffle, "Shuffle"},
    {{246, 62, 64, 43}, Action::Repeat, "Repeat"},
}};

inline constexpr std::array<Control, 3> playerControls{{
    {{10, 113, 64, 30}, Action::SeekBack, "-5 sec"},
    {{246, 113, 64, 30}, Action::SeekForward, "+5 sec"},
    {{10, 160, 64, 32}, Action::Stop, "Stop"},
}};

inline constexpr int wheelX = 160;
inline constexpr int wheelY = 135;
inline constexpr int wheelRadius = 81;
inline constexpr int wheelCenterRadius = 28;

constexpr Action wheelAction(int x, int y) {
    const int dx = x - wheelX;
    const int dy = y - wheelY;
    if (dx < -wheelRadius || dx > wheelRadius || dy < -wheelRadius || dy > wheelRadius) return Action::None;
    const int distance = dx * dx + dy * dy;
    if (distance > wheelRadius * wheelRadius) return Action::None;
    if (distance <= wheelCenterRadius * wheelCenterRadius) return Action::PlayPause;
    if (dx * dx > dy * dy) return dx < 0 ? Action::PreviousTrack : Action::NextTrack;
    return dy < 0 ? Action::VolumeUp : Action::VolumeDown;
}

inline constexpr Rect miniPlayer{12, 211, 296, 26};
inline constexpr std::array<Control, 4> miniControls{{
    {{12, 211, 179, 26}, Action::Player, "Player"},
    {{194, 211, 35, 26}, Action::PreviousTrack, "Previous"},
    {{232, 211, 37, 26}, Action::PlayPause, "Play"},
    {{272, 211, 36, 26}, Action::NextTrack, "Next"},
}};

constexpr bool hasMiniPlayer(Screen screen) {
    return screen == Screen::Library || screen == Screen::Queue || screen == Screen::Lists;
}

inline constexpr std::array<Control, 4> sourceControls{{
    {{12, 52, 296, 34}, Action::Tone, "Test tone"},
    {{12, 92, 296, 34}, Action::Wav, "test.wav"},
    {{12, 132, 296, 34}, Action::Mp3, "test.mp3"},
    {{12, 172, 296, 34}, Action::Vorbis, "test.ogg"},
}};

inline constexpr std::array<Control, 6> settingsControls{{
    {{12, 46, 296, 25}, Action::Appearance, "Appearance"},
    {{12, 74, 296, 25}, Action::MusicFolder, "Music folder"},
    {{12, 102, 296, 25}, Action::Rescan, "Refresh library"},
    {{12, 130, 296, 25}, Action::LidPlayback, "Closed-lid playback"},
    {{12, 158, 296, 25}, Action::Sources, "Test sources"},
    {{12, 186, 296, 25}, Action::Exit, "Exit Poket Music"},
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
    {{12, 96, 296, 21}, Action::Row0, ""},
    {{12, 119, 296, 21}, Action::Row1, ""},
    {{12, 142, 296, 21}, Action::Row2, ""},
    {{12, 165, 296, 21}, Action::Row3, ""},
}};

inline constexpr std::array<Control, 2> libraryPages{{
    {{12, 188, 72, 20}, Action::PreviousPage, "Previous"},
    {{236, 188, 72, 20}, Action::NextPage, "Next"},
}};

inline constexpr Control libraryActions{{100, 188, 120, 20}, Action::TrackMenu, "Track options"};
inline constexpr std::array<Control, 4> libraryRowOptions{{
    {{274, 96, 34, 21}, Action::Options0, "..."},
    {{274, 119, 34, 21}, Action::Options1, "..."},
    {{274, 142, 34, 21}, Action::Options2, "..."},
    {{274, 165, 34, 21}, Action::Options3, "..."},
}};

inline constexpr std::array<Control, 4> queueControls{{
    {{12, 46, 72, 30}, Action::Shuffle, "Shuffle"},
    {{87, 46, 72, 30}, Action::Repeat, "Repeat"},
    {{162, 46, 72, 30}, Action::MoveEntryUp, "Move up"},
    {{237, 46, 71, 30}, Action::MoveEntryDown, "Move down"},
}};
inline constexpr Control playQueueItem{{100, 188, 120, 20}, Action::PlayQueueItem, "Play selected"};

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

inline constexpr std::array<Control, 5> trackControls{{
    {{12, 48, 296, 29}, Action::PlayTrack, "Play from library"},
    {{12, 81, 296, 29}, Action::AddNext, "Play next"},
    {{12, 114, 296, 29}, Action::AddQueue, "Add to end of queue"},
    {{12, 147, 296, 29}, Action::AddList, "Add to playlist"},
    {{12, 180, 296, 29}, Action::Search, "Search library"},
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
    if (hasMiniPlayer(screen) && miniPlayer.contains(x, y)) return hit(miniControls, x, y);
    switch (screen) {
        case Screen::Player: {
            const auto wheel = wheelAction(x, y);
            if (wheel != Action::None) return wheel;
            const auto mode = hit(playbackModes, x, y);
            return mode == Action::None ? hit(playerControls, x, y) : mode;
        }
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
            if (screen == Screen::Queue && playQueueItem.bounds.contains(x, y)) return playQueueItem.action;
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
