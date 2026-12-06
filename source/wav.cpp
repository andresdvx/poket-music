#include "poket/wav.hpp"

#include <algorithm>
#include <climits>
#include <cstring>

namespace poket::music {
namespace {

std::uint32_t littleEndian(const unsigned char* data, unsigned bytes) {
    std::uint32_t value = 0;
    for (unsigned index = 0; index < bytes; ++index) {
        value |= std::uint32_t{data[index]} << (8 * index);
    }
    return value;
}

bool readBytes(std::FILE* file, void* data, std::size_t size) {
    return std::fread(data, 1, size, file) == size;
}

} // namespace

WavReader::~WavReader() { close(); }

void WavReader::close() {
    if (file_) {
        std::fclose(file_);
        file_ = nullptr;
    }
    channels_ = rate_ = bytesPerSample_ = remaining_ = dataBytes_ = 0;
    dataOffset_ = 0;
}

bool WavReader::open(const char* path) {
    close();
    file_ = std::fopen(path, "rb");
    if (!file_) {
        return false;
    }

    const auto parse = [this] {
        unsigned char header[12];
        if (!readBytes(file_, header, sizeof(header)) ||
            std::memcmp(header, "RIFF", 4) || std::memcmp(header + 8, "WAVE", 4)) {
            return false;
        }
        const auto end = std::uint64_t{littleEndian(header + 4, 4)} + 8;
        if (end < sizeof(header) || end > LONG_MAX || std::fseek(file_, 0, SEEK_END)) {
            return false;
        }
        const auto size = std::ftell(file_);
        if (size < 0 || static_cast<std::uint64_t>(size) < end) {
            return false;
        }

        // Bound header scanning even for files with thousands of tiny chunks.
        std::uint64_t position = sizeof(header);
        for (unsigned index = 0; index < 1024 && position + 8 <= end; ++index) {
            unsigned char chunk[8];
            if (std::fseek(file_, static_cast<long>(position), SEEK_SET) ||
                !readBytes(file_, chunk, sizeof(chunk))) {
                return false;
            }
            const auto length = littleEndian(chunk + 4, 4);
            const auto next = position + 8 + length + (length & 1U);
            if (next > end) {
                return false;
            }
            if (!std::memcmp(chunk, "fmt ", 4)) {
                unsigned char format[16];
                if (channels_ || length < sizeof(format) ||
                    !readBytes(file_, format, sizeof(format))) {
                    return false;
                }
                const auto channels = littleEndian(format + 2, 2);
                const auto rate = littleEndian(format + 4, 4);
                const auto bits = littleEndian(format + 14, 2);
                const auto alignment = channels * (bits / 8);
                if (littleEndian(format, 2) != 1 || channels < 1 || channels > 2 ||
                    rate < 8000 || rate > 48000 || bits < 8 || bits > 32 || bits % 8 ||
                    littleEndian(format + 12, 2) != alignment ||
                    littleEndian(format + 8, 4) != rate * alignment) {
                    return false;
                }
                channels_ = channels;
                rate_ = rate;
                bytesPerSample_ = bits / 8;
            } else if (!std::memcmp(chunk, "data", 4)) {
                if (!channels_ || !length || length % (channels_ * bytesPerSample_)) {
                    return false;
                }
                dataOffset_ = static_cast<long>(position + 8);
                remaining_ = dataBytes_ = length;
                return true;
            }
            position = next;
        }
        return false;
    };

    if (parse()) {
        return true;
    }
    close();
    return false;
}

std::uint64_t WavReader::frames() const {
    return file_ ? dataBytes_ / (channels_ * bytesPerSample_) : 0;
}

bool WavReader::seek(std::uint64_t frame) {
    if (!file_ || frame > frames()) {
        return false;
    }
    const auto offset = static_cast<std::uint32_t>(frame * channels_ * bytesPerSample_);
    if (std::fseek(file_, dataOffset_ + static_cast<long>(offset), SEEK_SET)) {
        return false;
    }
    remaining_ = dataBytes_ - offset;
    return true;
}

bool WavReader::read(std::int16_t* pcm, std::size_t capacity, std::size_t& frames) {
    frames = 0;
    if (!file_) {
        return false;
    }
    const auto frameBytes = channels_ * bytesPerSample_;
    unsigned char input[8192];
    const auto count = std::min({capacity, std::size_t(remaining_ / frameBytes),
                                 sizeof(input) / frameBytes});
    const auto bytes = count * frameBytes;
    if (bytes && !readBytes(file_, input, bytes)) {
        return false;
    }
    for (std::size_t sample = 0; sample < count * channels_; ++sample) {
        const auto* data = input + sample * bytesPerSample_;
        if (bytesPerSample_ == 1) {
            pcm[sample] = static_cast<std::int16_t>((int(data[0]) - 128) * 256);
        } else {
            const int value = littleEndian(data + bytesPerSample_ - 2, 2);
            pcm[sample] = static_cast<std::int16_t>(value < 32768 ? value : value - 65536);
        }
    }
    remaining_ -= bytes;
    frames = count;
    return true;
}

} // namespace poket::music
