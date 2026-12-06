#include "poket/audio_decoder.hpp"

#include <climits>
#include <cstdio>
#include <new>

#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

namespace poket::music {
namespace {

class VorbisDecoder final : public AudioDecoder {
public:
    ~VorbisDecoder() override { close(); }

    bool open(const char* path) override {
        close();
        constexpr int arenaBytes = 2 * 1024 * 1024;
        arena_.reset(new (std::nothrow) char[arenaBytes]);
        if (!arena_) {
            return false;
        }
        file_ = std::fopen(path, "rb");
        if (file_ && !std::fseek(file_, 0, SEEK_END)) {
            const auto length = std::ftell(file_);
            if (length > 0 && static_cast<unsigned long>(length) <= INT_MAX &&
                !std::fseek(file_, 0, SEEK_SET)) {
                const stb_vorbis_alloc allocation{arena_.get(), arenaBytes};
                decoder_ = stb_vorbis_open_file_section(file_, 0, nullptr, &allocation,
                                                         static_cast<unsigned>(length));
            }
        }
        if (decoder_) {
            const auto info = stb_vorbis_get_info(decoder_);
            channels_ = info.channels;
            rate_ = info.sample_rate;
            frames_ = stb_vorbis_stream_length_in_samples(decoder_);
            if (channels_ >= 1 && channels_ <= 2 && rate_ >= 8000 && rate_ <= 48000 &&
                frames_ && !stb_vorbis_get_error(decoder_) && !std::ferror(file_)) {
                return true;
            }
        }
        close();
        return false;
    }

    unsigned channels() const override { return channels_; }
    unsigned rate() const override { return rate_; }
    std::uint64_t frames() const override { return frames_; }

    std::string_view comment(std::string_view key) const override {
        if (!decoder_) return {};
        const auto tags = stb_vorbis_get_comment(decoder_);
        for (int i = 0; i < tags.comment_list_length; ++i) {
            const std::string_view entry(tags.comment_list[i]);
            const auto colon = entry.find('=');
            if (colon != key.size()) continue;
            bool matches = true;
            for (std::size_t j = 0; j < colon; ++j) {
                auto ch = entry[j];
                if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
                matches &= ch == key[j];
            }
            if (matches) return entry.substr(colon + 1);
        }
        return {};
    }

    bool read(std::int16_t* pcm, std::size_t capacity, std::size_t& count) override {
        count = 0;
        if (!decoder_ || capacity > static_cast<unsigned>(INT_MAX) / channels_) {
            return false;
        }
        if (!atEnd_) {
            count = stb_vorbis_get_samples_short_interleaved(
                decoder_, channels_, pcm, static_cast<int>(capacity * channels_));
        }
        return !stb_vorbis_get_error(decoder_) && !std::ferror(file_);
    }

    bool seek(std::uint64_t frame) override {
        if (!decoder_ || frame > frames_) {
            return false;
        }
        atEnd_ = frame == frames_;
        return atEnd_ || stb_vorbis_seek(decoder_, static_cast<unsigned>(frame));
    }

private:
    void close() {
        if (decoder_) {
            stb_vorbis_close(decoder_);
            decoder_ = nullptr;
        }
        if (file_) {
            std::fclose(file_);
            file_ = nullptr;
        }
        arena_.reset();
        channels_ = rate_ = frames_ = 0;
        atEnd_ = false;
    }

    std::unique_ptr<char[]> arena_;
    std::FILE* file_ = nullptr;
    stb_vorbis* decoder_ = nullptr;
    unsigned channels_ = 0;
    unsigned rate_ = 0;
    unsigned frames_ = 0;
    bool atEnd_ = false;
};

} // namespace

std::unique_ptr<AudioDecoder> makeVorbisDecoder() {
    return std::unique_ptr<AudioDecoder>(new (std::nothrow) VorbisDecoder);
}

} // namespace poket::music
