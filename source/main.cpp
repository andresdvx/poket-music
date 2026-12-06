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
    if (keys & KEY_Y) return Action::Sources;
    if (keys & KEY_SELECT) return Action::ToggleView;
    if (keys & KEY_A) return Action::Confirm;
    if (keys & KEY_DUP) return Action::Up;
    if (keys & KEY_DDOWN) return Action::Down;
    if (keys & (KEY_DLEFT | KEY_L)) return Action::SeekBack;
    if (keys & (KEY_DRIGHT | KEY_R)) return Action::SeekForward;
    if (keys & KEY_TOUCH) {
        touchPosition touch{};
        hidTouchRead(&touch);
        return touchAction(screen, touch.px, touch.py);
    }
    return Action::None;
}

bool applyAction(Action action, PlayerView& view, AudioEngine& audio) {
    if (action == Action::Confirm) {
        switch (view.screen) {
            case Screen::Player:
                action = view.playerFocus == 0 ? Action::PlayPause : Action::Stop;
                break;
            case Screen::Sources: action = sourceControls[view.sourceFocus].action; break;
            case Screen::Settings: action = settingsControls[view.settingsFocus].action; break;
        }
    }

    switch (action) {
        case Action::Player:
        case Action::Back:
            view.screen = Screen::Player;
            break;
        case Action::Sources: view.screen = Screen::Sources; break;
        case Action::Settings: view.screen = Screen::Settings; break;
        case Action::OpenSettings:
            view.screen = view.screen == Screen::Settings ? Screen::Player : Screen::Settings;
            break;
        case Action::ToggleView:
            view.screen = view.screen == Screen::Player ? Screen::Sources : Screen::Player;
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
            }
            break;
        }
        case Action::PlayPause: {
            const auto playback = audio.snapshot();
            if (playback.state == AudioState::Playing || playback.state == AudioState::Paused) {
                audio.send(AudioCommand::TogglePause);
            } else if (playback.state != AudioState::Loading) {
                audio.send(playback.track == AudioCommand::None ? sources[view.sourceFocus] : playback.track);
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
    AudioEngine audio;
    PlayerView view;
    while (aptMainLoop() && applyAction(inputAction(view.screen), view, audio)) {
        ui.draw(view, audio.snapshot());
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
