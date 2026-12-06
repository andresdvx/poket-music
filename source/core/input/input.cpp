#include "input.hpp"
#include "poket/player_ui.hpp"

namespace poket::music {

Action inputAction(const PlayerView& view) {
    const auto screen = view.screen;
    hidScanInput();
    const auto keys = hidKeysDown();
    if (keys & KEY_START) return Action::OpenSettings;
    if (keys & KEY_B) return Action::Back;
    if (keys & KEY_X) return Action::PlayPause;
    if (keys & KEY_Y) {
        if (screen == Screen::Library) return Action::TrackMenu;
        if (screen == Screen::Queue) return Action::Shuffle;
        if (screen == Screen::Lists && !view.pickingPlaylist) return view.playlist ? Action::RemoveEntry : Action::NewList;
        return Action::Library;
    }
    if (keys & KEY_SELECT) return screen == Screen::Player ? Action::Display : Action::ToggleView;
    if (keys & KEY_A) return Action::Confirm;
    if (keys & KEY_DUP) return Action::Up;
    if (keys & KEY_DDOWN) return Action::Down;
    if (screen == Screen::Library) {
        if (keys & KEY_L) return Action::PreviousPage;
        if (keys & KEY_R) return Action::NextPage;
        if (keys & KEY_DLEFT) return Action::PreviousTab;
        if (keys & KEY_DRIGHT) return Action::NextTab;
    }
    if (screen == Screen::Queue || screen == Screen::Lists) {
        if (keys & KEY_L) return Action::PreviousPage;
        if (keys & KEY_R) return Action::NextPage;
        if (screen == Screen::Lists && view.playlist) {
            if (keys & KEY_DLEFT) return Action::MoveEntryUp;
            if (keys & KEY_DRIGHT) return Action::MoveEntryDown;
        } else if (screen == Screen::Lists && !view.pickingPlaylist) {
            if (keys & KEY_DLEFT) return Action::RenameList;
            if (keys & KEY_DRIGHT) return Action::History;
        } else if (screen == Screen::Queue) {
            if (keys & KEY_DLEFT) return Action::MoveEntryUp;
            if (keys & KEY_DRIGHT) return Action::MoveEntryDown;
        }
    }
    if (keys & KEY_L) return Action::PreviousTrack;
    if (keys & KEY_R) return Action::NextTrack;
    if (keys & KEY_DLEFT) return Action::SeekBack;
    if (keys & KEY_DRIGHT) return Action::SeekForward;
    if (keys & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        return touchAction(screen, touch.px, touch.py, view.playlist.has_value());
    }
    return Action::None;
}

} // namespace poket::music
