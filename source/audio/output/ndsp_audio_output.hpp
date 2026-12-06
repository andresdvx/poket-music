#pragma once

#include <array>
#include "audio/buffers/audio_buffer.hpp"

namespace poket::music {

class NdspAudioOutput {
public:
    static constexpr unsigned framesPerBuffer = 1024;

    struct Position {
        const s16* pcm = nullptr;
        unsigned frames = 0;
        unsigned offset = 0;
        std::uint64_t played = 0;
    };

    NdspAudioOutput() = default;
    ~NdspAudioOutput();
    NdspAudioOutput(const NdspAudioOutput&) = delete;
    NdspAudioOutput& operator=(const NdspAudioOutput&) = delete;

    const char* open(unsigned channels, unsigned rate);
    void close();
    void pause(bool paused);
    void volume(unsigned percent);
    s16* writable();
    bool submit(unsigned frames, std::uint64_t firstFrame);
    bool drained() const;
    Position position() const;

private:
    static constexpr unsigned bufferCount = 3;
    std::array<AudioBuffer, bufferCount> buffers_{};
    s16* samples_ = nullptr;
    unsigned channels_ = 0;
    unsigned next_ = 0;
    bool initialized_ = false;
};

} // namespace poket::music
