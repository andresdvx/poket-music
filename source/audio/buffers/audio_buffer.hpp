#pragma once

#include <3ds.h>
#include <cstdint>

namespace poket::music {

struct AudioBuffer {
    ndspWaveBuf wave{};
    std::uint64_t firstFrame = 0;

    bool busy() const {
        const auto status = static_cast<const volatile ndspWaveBuf&>(wave).status;
        return status == NDSP_WBUF_QUEUED || status == NDSP_WBUF_PLAYING;
    }
};

} // namespace poket::music
