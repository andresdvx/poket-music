#include "poket/navigation.hpp"

using namespace poket::music;

static_assert(touchAction(Screen::Player, 12, 8) == Action::Player);
static_assert(touchAction(Screen::Player, 111, 12) == Action::None);
static_assert(touchAction(Screen::Player, 112, 12) == Action::Library);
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
static_assert(touchAction(Screen::Settings, 160, 65) == Action::Theme);
static_assert(touchAction(Screen::Settings, 160, 98) == Action::MusicFolder);
static_assert(touchAction(Screen::Settings, 160, 130) == Action::Rescan);
static_assert(touchAction(Screen::Settings, 160, 169) == Action::Sources);
static_assert(touchAction(Screen::Settings, 160, 200) == Action::Exit);
static_assert(touchAction(Screen::Settings, -1, 80) == Action::None);
static_assert(touchAction(Screen::Library, 25, 56) == Action::Songs);
static_assert(touchAction(Screen::Library, 88, 56) == Action::Artists);
static_assert(touchAction(Screen::Library, 145, 56) == Action::Albums);
static_assert(touchAction(Screen::Library, 205, 56) == Action::Folders);
static_assert(touchAction(Screen::Library, 280, 56) == Action::Search);
static_assert(touchAction(Screen::Library, 100, 99) == Action::Row0);
static_assert(touchAction(Screen::Library, 100, 123) == Action::None);
static_assert(touchAction(Screen::Library, 100, 206) == Action::Row3);
static_assert(touchAction(Screen::Library, 250, 215) == Action::NextPage);
static_assert(moveFocus(0, 4, false) == 3);
static_assert(moveFocus(3, 4, true) == 0);
