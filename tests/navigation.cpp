#include "poket/navigation.hpp"

using poket::music::nextScreen;
using poket::music::Screen;

static_assert(nextScreen(Screen::Home, false, false, false) == Screen::Home);
static_assert(nextScreen(Screen::Home, false, true, false) == Screen::Home);
static_assert(nextScreen(Screen::Home, true, false, false) == Screen::AudioTest);
static_assert(nextScreen(Screen::AudioTest, true, false, false) == Screen::AudioTest);
static_assert(nextScreen(Screen::AudioTest, false, true, false) == Screen::Home);
static_assert(nextScreen(Screen::Home, true, false, true) == Screen::Exit);
static_assert(nextScreen(Screen::AudioTest, false, true, true) == Screen::Exit);
