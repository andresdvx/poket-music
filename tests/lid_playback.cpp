#include "poket/lid_playback.hpp"

using poket::music::keepPlaybackAwake;

static_assert(keepPlaybackAwake(true, true, true, false, false));
static_assert(keepPlaybackAwake(true, true, false, true, true));
static_assert(keepPlaybackAwake(true, true, false, true, false));
static_assert(keepPlaybackAwake(true, true, false, false, true));
static_assert(!keepPlaybackAwake(true, true, false, false, false));
static_assert(!keepPlaybackAwake(true, false, true, true, true));
static_assert(!keepPlaybackAwake(false, true, true, true, true));
