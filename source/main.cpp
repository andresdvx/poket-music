#include <3ds.h>
#include <cstdio>

#include "poket/audio_engine.hpp"
#include "poket/navigation.hpp"

namespace poket::music {
namespace {

class Graphics {
public:
    Graphics() { gfxInitDefault(); }
    ~Graphics() { gfxExit(); }
    Graphics(const Graphics&) = delete;
    Graphics& operator=(const Graphics&) = delete;
};

void drawMenu(Screen screen, const char* audioStatus) {
    consoleClear();
    if (screen == Screen::AudioTest) {
        std::printf("Audio test menu\n\n%s\n\n"
                    "[A] Play test tone\n[Y] Play /Music/test.wav\n"
                    "[X] Pause / resume\n[L] Stop\n[B] Back\n[START] Exit\n",
                    audioStatus);
    } else {
        std::puts("Welcome to Poket Music!\n\n[A] Audio test menu\n[START] Exit");
    }
}

} // namespace

int run() {
    const Graphics graphics;
    PrintConsole top{};
    PrintConsole bottom{};

    consoleInit(GFX_TOP, &top);
    std::puts("POKET MUSIC\n\nYour music in your pocket.\nVersion 0.0.1");
    consoleInit(GFX_BOTTOM, &bottom);

    AudioEngine audio;
    auto screen = Screen::Home;
    const char* displayedStatus = audio.status();
    drawMenu(screen, displayedStatus);

    while (aptMainLoop()) {
        hidScanInput();
        const auto keys = hidKeysDown();
        const auto next = nextScreen(screen, keys & KEY_A, keys & KEY_B, keys & KEY_START);
        if (next == Screen::Exit) {
            break;
        }
        if (next != screen) {
            if (screen == Screen::AudioTest) {
                audio.send(AudioCommand::Stop);
            }
            screen = next;
            displayedStatus = audio.status();
            drawMenu(screen, displayedStatus);
        } else if (screen == Screen::AudioTest) {
            if (keys & KEY_L) {
                audio.send(AudioCommand::Stop);
            } else if (keys & KEY_A) {
                audio.send(AudioCommand::Tone);
            } else if (keys & KEY_Y) {
                audio.send(AudioCommand::Wav);
            } else if (keys & KEY_X) {
                audio.send(AudioCommand::TogglePause);
            }
            const auto* status = audio.status();
            if (displayedStatus != status) {
                displayedStatus = status;
                drawMenu(screen, displayedStatus);
            }
        }
        gspWaitForVBlank();
    }
    return 0;
}

} // namespace poket::music

int main() {
    return poket::music::run();
}
