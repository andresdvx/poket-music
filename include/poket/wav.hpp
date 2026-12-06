#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include "poket/audio_decoder.hpp"

namespace poket::music {

class WavReader final : public AudioDecoder {
public:
    WavReader() = default;
    ~WavReader() override;
    WavReader(const WavReader&) = delete;
    WavReader& operator=(const WavReader&) = delete;

    bool open(const char* path) override;
    void close();
    bool read(std::int16_t* pcm, std::size_t capacity, std::size_t& frames) override;
    unsigned channels() const override { return channels_; }
    unsigned rate() const override { return rate_; }
    std::uint64_t frames() const override;
    bool seek(std::uint64_t frame) override;

private:
    std::FILE* file_ = nullptr;
    unsigned channels_ = 0;
    unsigned rate_ = 0;
    unsigned bytesPerSample_ = 0;
    std::uint32_t remaining_ = 0;
    std::uint32_t dataBytes_ = 0;
    long dataOffset_ = 0;
};

} // namespace poket::music
