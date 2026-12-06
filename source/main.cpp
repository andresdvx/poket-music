#include "poket/player_ui.hpp"

#include <cstdio>

namespace poket::music {
namespace {

class Graphics {
public:
    Graphics() { gfxInitDefault(); }
    ~Graphics() { gfxExit(); }
    Graphics(const Graphics&) = delete;
    Graphics& operator=(const Graphics&) = delete;
};

constexpr std::array<AudioCommand, 4> sources{
    AudioCommand::Tone, AudioCommand::Wav, AudioCommand::Mp3, AudioCommand::Vorbis
};

Action inputAction(Screen screen) {
    hidScanInput();
    const auto keys = hidKeysDown();
    if (keys & KEY_START) return Action::OpenSettings;
    if (keys & KEY_B) return Action::Back;
    if (keys & KEY_X) return Action::PlayPause;
    if (keys & KEY_Y) return screen == Screen::Library ? Action::Search : Action::Library;
    if (keys & KEY_SELECT) return Action::ToggleView;
    if (keys & KEY_A) return Action::Confirm;
    if (keys & KEY_DUP) return Action::Up;
    if (keys & KEY_DDOWN) return Action::Down;
    if (screen == Screen::Library) {
        if (keys & KEY_L) return Action::PreviousPage;
        if (keys & KEY_R) return Action::NextPage;
        if (keys & KEY_DLEFT) return Action::PreviousTab;
        if (keys & KEY_DRIGHT) return Action::NextTab;
    }
    if (keys & (KEY_DLEFT | KEY_L)) return Action::SeekBack;
    if (keys & (KEY_DRIGHT | KEY_R)) return Action::SeekForward;
    if (keys & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        return touchAction(screen, touch.px, touch.py);
    }
    return Action::None;
}

bool keyboard(std::string& text, const char* hint) {
    SwkbdState state;
    char input[768]{};
    swkbdInit(&state, SWKBD_TYPE_NORMAL, 2, 240);
    swkbdSetHintText(&state, hint);
    swkbdSetInitialText(&state, text.c_str());
    if (swkbdInputText(&state, input, sizeof(input)) != SWKBD_BUTTON_CONFIRM) return false;
    text = input;
    return true;
}

void activateLibrary(LibraryView& library, PlayerView& view, AudioEngine& audio) {
    if (const auto* track = library.activate()) {
        audio.play(std::make_shared<Track>(*track));
        view.screen = Screen::Player;
        view.playerFocus = 0;
    }
}

bool applyAction(Action action, PlayerView& view, AudioEngine& audio, LibraryView& library,
                 LibraryService& service, const LibraryStatus& status) {
    if (action == Action::Confirm) {
        switch (view.screen) {
            case Screen::Player:
                action = view.playerFocus == 0 ? Action::PlayPause : Action::Stop;
                break;
            case Screen::Sources: action = sourceControls[view.sourceFocus].action; break;
            case Screen::Settings: action = settingsControls[view.settingsFocus].action; break;
            case Screen::Library: activateLibrary(library, view, audio); return true;
        }
    }

    switch (action) {
        case Action::Player:
            view.screen = Screen::Player;
            break;
        case Action::Back:
            if (view.screen == Screen::Library && library.back()) break;
            view.screen = view.screen == Screen::Sources ? Screen::Settings : Screen::Player;
            break;
        case Action::Library: view.screen = Screen::Library; break;
        case Action::Sources: view.screen = Screen::Sources; break;
        case Action::Settings: view.screen = Screen::Settings; break;
        case Action::OpenSettings:
            view.screen = view.screen == Screen::Settings ? Screen::Player : Screen::Settings;
            break;
        case Action::ToggleView:
            view.screen = view.screen == Screen::Player ? Screen::Library : Screen::Player;
            break;
        case Action::Up:
        case Action::Down: {
            const bool forward = action == Action::Down;
            switch (view.screen) {
                case Screen::Player:
                    view.playerFocus = moveFocus(view.playerFocus, 2, forward);
                    break;
                case Screen::Sources:
                    view.sourceFocus = moveFocus(view.sourceFocus, sources.size(), forward);
                    break;
                case Screen::Settings:
                    view.settingsFocus = moveFocus(view.settingsFocus, settingsControls.size(), forward);
                    break;
                case Screen::Library: library.move(forward); break;
            }
            break;
        }
        case Action::PlayPause: {
            const auto playback = audio.snapshot();
            if (playback.state == AudioState::Playing || playback.state == AudioState::Paused) {
                audio.send(AudioCommand::TogglePause);
            } else if (playback.state != AudioState::Loading) {
                if (playback.file) audio.play(playback.file);
                else audio.send(playback.track == AudioCommand::None ? sources[view.sourceFocus] : playback.track);
            }
            break;
        }
        case Action::SeekBack: audio.send(AudioCommand::SeekBack); break;
        case Action::SeekForward: audio.send(AudioCommand::SeekForward); break;
        case Action::Stop: audio.send(AudioCommand::Stop); break;
        case Action::Tone:
        case Action::Wav:
        case Action::Mp3:
        case Action::Vorbis:
            for (unsigned index = 0; index < sourceControls.size(); ++index) {
                if (sourceControls[index].action == action) {
                    view.sourceFocus = index;
                    audio.send(sources[index]);
                    view.screen = Screen::Player;
                    view.playerFocus = 0;
                    break;
                }
            }
            break;
        case Action::Theme: view.lightTheme = !view.lightTheme; break;
        case Action::MusicFolder: {
            std::string root = status.library ? status.library->root : defaultMusicRoot;
            if (keyboard(root, "Music folder (sdmc:/...)")) {
                view.invalidRoot = !validMusicRoot(root);
                if (!view.invalidRoot) {
                    service.scan(std::move(root));
                    view.screen = Screen::Library;
                }
            }
            break;
        }
        case Action::Rescan:
            service.scan();
            view.screen = Screen::Library;
            break;
        case Action::Songs: library.open(LibraryTab::Songs); break;
        case Action::Artists: library.open(LibraryTab::Artists); break;
        case Action::Albums: library.open(LibraryTab::Albums); break;
        case Action::Folders: library.open(LibraryTab::Folders); break;
        case Action::Search: {
            auto query = library.query();
            if (keyboard(query, "Title, artist, album or filename")) library.search(std::move(query));
            break;
        }
        case Action::PreviousPage: library.page(false); break;
        case Action::NextPage: library.page(true); break;
        case Action::PreviousTab:
        case Action::NextTab:
            library.open(static_cast<LibraryTab>(moveFocus(static_cast<unsigned>(library.tab()),
                         libraryTabs.size(), action == Action::NextTab)));
            break;
        case Action::Row0:
        case Action::Row1:
        case Action::Row2:
        case Action::Row3:
            if (library.selectVisible(static_cast<unsigned>(action) - static_cast<unsigned>(Action::Row0))) {
                activateLibrary(library, view, audio);
            }
            break;
        case Action::Exit: return false;
        case Action::None:
        case Action::Confirm: break;
    }
    return true;
}

bool runPlayer() {
    PlayerUi ui;
    if (!ui.ready()) {
        return false;
    }
    LibraryService service;
    AudioEngine audio;
    PlayerView view;
    LibraryView library;
    std::shared_ptr<const Track> artworkTrack;
    while (aptMainLoop()) {
        const auto status = service.status();
        library.update(status.library);
        if (!applyAction(inputAction(view.screen), view, audio, library, service, status)) break;
        const auto playback = audio.snapshot();
        if (playback.file != artworkTrack) {
            artworkTrack = playback.file;
            service.cover(artworkTrack);
        }
        ui.draw(view, playback, library, status, service.artwork());
    }
    return true;
}

} // namespace

int run() {
    const Graphics graphics;
    if (runPlayer()) {
        return 0;
    }

    consoleInit(GFX_BOTTOM, nullptr);
    std::puts("Poket Music\n\nGraphics could not start.\n\n[START] Exit");
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) {
            break;
        }
        gspWaitForVBlank();
    }
    return 1;
}

} // namespace poket::music

int main() {
    return poket::music::run();
}
