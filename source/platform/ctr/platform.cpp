#include "platform.hpp"

#include <3ds.h>

namespace poket::music {

HomeButtonBlock::HomeButtonBlock() : wasAllowed_(aptIsHomeAllowed()) {
    aptSetHomeAllowed(false);
}

HomeButtonBlock::~HomeButtonBlock() {
    aptSetHomeAllowed(wasAllowed_);
}

Graphics::Graphics() { gfxInitDefault(); }
Graphics::~Graphics() { gfxExit(); }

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

} // namespace poket::music
