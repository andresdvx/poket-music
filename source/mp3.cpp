#include "poket/audio_decoder.hpp"

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <new>

namespace {
void* resizeMp3Index(void* pointer, std::size_t bytes) {
    return bytes <= 4 * 1024 * 1024 ? std::realloc(pointer, bytes) : nullptr;
}
}

#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#define MINIMP3_NO_STDIO
#define MINIMP3_MALLOC std::malloc
#define MINIMP3_FREE std::free
#define MINIMP3_REALLOC resizeMp3Index
#define MINIMP3_IMPLEMENTATION
#include <minimp3_ex.h>

namespace poket::music {
namespace {

class Mp3Decoder final : public AudioDecoder {
public:
    ~Mp3Decoder() override { close(); }

    bool open(const char* path) override {
        close();
        file_ = std::fopen(path, "rb");
        if (!file_) {
            return false;
        }
        io_ = {readInput, file_, seekInput, file_};
        if (mp3dec_ex_open_cb(&decoder_, &io_, MP3D_SEEK_TO_SAMPLE) ||
            std::ferror(file_) || decoder_.info.layer != 3 ||
            channels() < 1 || channels() > 2 || rate() < 8000 || rate() > 48000 ||
            frames() == 0) {
            close();
            return false;
        }
        return true;
    }

    unsigned channels() const override { return decoder_.info.channels; }
    unsigned rate() const override { return decoder_.info.hz; }
    std::uint64_t frames() const override { return channels() ? decoder_.samples / channels() : 0; }

    bool read(std::int16_t* pcm, std::size_t capacity, std::size_t& count) override {
        count = 0;
        if (!file_ || capacity > SIZE_MAX / channels()) {
            return false;
        }
        const auto samples = mp3dec_ex_read(&decoder_, pcm, capacity * channels());
        count = samples / channels();
        return !decoder_.last_error && !std::ferror(file_) && samples % channels() == 0;
    }

    bool seek(std::uint64_t frame) override {
        return file_ && frame <= frames() && !mp3dec_ex_seek(&decoder_, frame * channels());
    }

private:
    static std::size_t readInput(void* buffer, std::size_t bytes, void* context) {
        return std::fread(buffer, 1, bytes, static_cast<std::FILE*>(context));
    }

    static int seekInput(std::uint64_t offset, void* context) {
        return offset > LONG_MAX ? -1 :
            std::fseek(static_cast<std::FILE*>(context), static_cast<long>(offset), SEEK_SET);
    }

    void close() {
        if (file_) {
            mp3dec_ex_close(&decoder_);
            std::fclose(file_);
            file_ = nullptr;
        }
    }

    std::FILE* file_ = nullptr;
    mp3dec_ex_t decoder_{};
    mp3dec_io_t io_{};
};

} // namespace

std::unique_ptr<AudioDecoder> makeMp3Decoder() {
    return std::unique_ptr<AudioDecoder>(new (std::nothrow) Mp3Decoder);
}

} // namespace poket::music
