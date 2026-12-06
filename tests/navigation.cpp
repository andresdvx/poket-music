#include "poket/navigation.hpp"

using namespace poket::music;

static_assert(touchAction(Screen::Player, 12, 8) == Action::Player);
static_assert(touchAction(Screen::Player, 111, 12) == Action::None);
static_assert(touchAction(Screen::Player, 112, 12) == Action::Sources);
static_assert(touchAction(Screen::Sources, 212, 38) == Action::Settings);
static_assert(touchAction(Screen::Sources, 212, 39) == Action::None);
static_assert(touchAction(Screen::Player, 50, 100) == Action::SeekBack);
static_assert(touchAction(Screen::Player, 160, 100) == Action::PlayPause);
static_assert(touchAction(Screen::Player, 265, 100) == Action::SeekForward);
static_assert(touchAction(Screen::Player, 160, 164) == Action::Stop);
static_assert(touchAction(Screen::Sources, 160, 70) == Action::Tone);
static_assert(touchAction(Screen::Sources, 160, 110) == Action::Wav);
static_assert(touchAction(Screen::Sources, 160, 150) == Action::Mp3);
static_assert(touchAction(Screen::Sources, 160, 190) == Action::Vorbis);
static_assert(touchAction(Screen::Settings, 160, 80) == Action::Theme);
static_assert(touchAction(Screen::Settings, 160, 140) == Action::Exit);
static_assert(touchAction(Screen::Settings, -1, 80) == Action::None);
static_assert(moveFocus(0, 4, false) == 3);
static_assert(moveFocus(3, 4, true) == 0);
