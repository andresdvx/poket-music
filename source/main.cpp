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

void drawMenu(Screen screen, const AudioEngine& audio) {
    consoleClear();
    if (screen == Screen::AudioTest) {
        const auto elapsed = audio.elapsed();
        const auto duration = audio.duration();
        std::printf("Audio test menu\n\n%s\n%u:%02u / %u:%02u\n\n"
                    "[A] Test tone\n[Y] /Music/test.wav\n"
                    "[Up] /Music/test.mp3\n[Down] /Music/test.ogg\n"
                    "[Left/Right] Seek 5 seconds\n"
                    "[X] Pause / resume\n[L] Stop\n[B] Back\n[START] Exit\n",
                    audio.status(), elapsed / 60, elapsed % 60, duration / 60, duration % 60);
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
    unsigned displayedElapsed = audio.elapsed();
    unsigned displayedDuration = audio.duration();
    drawMenu(screen, audio);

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
            displayedElapsed = audio.elapsed();
            displayedDuration = audio.duration();
            drawMenu(screen, audio);
        } else if (screen == Screen::AudioTest) {
            if (keys & KEY_L) {
                audio.send(AudioCommand::Stop);
            } else if (keys & KEY_A) {
                audio.send(AudioCommand::Tone);
            } else if (keys & KEY_Y) {
                audio.send(AudioCommand::Wav);
            } else if (keys & KEY_DUP) {
                audio.send(AudioCommand::Mp3);
            } else if (keys & KEY_DDOWN) {
                audio.send(AudioCommand::Vorbis);
            } else if (keys & KEY_DLEFT) {
                audio.send(AudioCommand::SeekBack);
            } else if (keys & KEY_DRIGHT) {
                audio.send(AudioCommand::SeekForward);
            } else if (keys & KEY_X) {
                audio.send(AudioCommand::TogglePause);
            }
            const auto* status = audio.status();
            const auto elapsed = audio.elapsed();
            const auto duration = audio.duration();
            if (displayedStatus != status || displayedElapsed != elapsed || displayedDuration != duration) {
                displayedStatus = status;
                displayedElapsed = elapsed;
                displayedDuration = duration;
                drawMenu(screen, audio);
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
