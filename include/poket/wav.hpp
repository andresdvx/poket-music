#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace poket::music {

class WavReader {
public:
    WavReader() = default;
    ~WavReader();
    WavReader(const WavReader&) = delete;
    WavReader& operator=(const WavReader&) = delete;

    bool open(const char* path);
    void close();
    bool read(std::int16_t* pcm, std::size_t capacity, std::size_t& frames);
    unsigned channels() const { return channels_; }
    unsigned rate() const { return rate_; }

private:
    std::FILE* file_ = nullptr;
    unsigned channels_ = 0;
    unsigned rate_ = 0;
    unsigned bytesPerSample_ = 0;
    std::uint32_t remaining_ = 0;
};

} // namespace poket::music
