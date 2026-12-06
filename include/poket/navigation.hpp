#pragma once

namespace poket::music {

enum class Screen { Home, AudioTest, Exit };

constexpr Screen nextScreen(Screen current, bool select, bool back, bool exit) {
    if (exit) {
        return Screen::Exit;
    }
    if (current == Screen::Home && select) {
        return Screen::AudioTest;
    }
    if (current == Screen::AudioTest && back) {
        return Screen::Home;
    }
    return current;
}

} // namespace poket::music
