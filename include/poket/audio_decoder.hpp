#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>

namespace poket::music {

class AudioDecoder {
public:
    virtual ~AudioDecoder() = default;
    virtual bool open(const char* path) = 0;
    virtual unsigned channels() const = 0;
    virtual unsigned rate() const = 0;
    virtual std::uint64_t frames() const = 0;
    // Capacity and returned count are PCM frames. Zero frames indicates EOF.
    virtual bool read(std::int16_t* pcm, std::size_t capacity, std::size_t& count) = 0;
    virtual bool seek(std::uint64_t frame) = 0;
    virtual std::string_view comment(std::string_view) const { return {}; }
};

std::unique_ptr<AudioDecoder> makeMp3Decoder();
std::unique_ptr<AudioDecoder> makeVorbisDecoder();

} // namespace poket::music
