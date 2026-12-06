#pragma once

#include "poket/audio_engine.hpp"
#include "poket/playback_controller.hpp"
#include "ui/components/canvas.hpp"

namespace poket::music {

void transportButton(const Canvas& canvas, const Palette& theme, const Control& control,
                     const PlaybackSnapshot& playback, const PlaybackController& controller,
                     bool mini);

void drawWheel(const Canvas& canvas, const Palette& theme, const PlaybackSnapshot& playback,
               const PlaybackController& controller, bool focused);

} // namespace poket::music
