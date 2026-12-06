#pragma once

namespace poket::music {

constexpr bool keepPlaybackAwake(bool enabled, bool foreground, bool playing,
                                 bool preparingTrack, bool startupIdle) {
    return enabled && foreground && (startupIdle || playing || preparingTrack);
}

} // namespace poket::music
