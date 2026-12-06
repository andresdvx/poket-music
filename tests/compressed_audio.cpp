#include "poket/audio_decoder.hpp"

#include <array>
#include <cassert>
#include <cstdio>

using poket::music::AudioDecoder;

namespace {

void check(AudioDecoder& decoder, const char* path, const char* wrongFormat) {
    constexpr std::size_t block = 256;
    std::array<std::int16_t, block * 2> first{}, pcm{};
    std::size_t count = 0;

    assert(!decoder.open(wrongFormat));
    assert(decoder.open(path));
    const auto frames = decoder.frames();
    assert(frames > block * 4 && decoder.channels() >= 1 && decoder.channels() <= 2);
    assert(decoder.read(first.data(), block, count) && count == block);
    assert(decoder.seek(frames / 2));
    assert(decoder.read(pcm.data(), block, count) && count == block);
    assert(decoder.seek(0));
    assert(decoder.read(pcm.data(), block, count) && count == block && pcm == first);
    assert(!decoder.seek(frames + 1));
    assert(decoder.seek(frames));
    assert(decoder.read(pcm.data(), block, count) && count == 0);
    assert(decoder.seek(frames - 16));
    assert(decoder.read(pcm.data(), block, count) && count == 16);
    assert(decoder.read(pcm.data(), block, count) && count == 0);

    assert(decoder.open(path));
    std::uint64_t decoded = 0;
    do {
        assert(decoder.read(pcm.data(), block, count));
        decoded += count;
        assert(decoded <= frames);
    } while (count != 0);
    assert(decoded == frames);
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 3 && argc != 5) {
        std::fprintf(stderr, "Usage: %s track.mp3 track.ogg [broken.mp3 broken.ogg]\n", argv[0]);
        return 2;
    }
    auto mp3 = poket::music::makeMp3Decoder();
    auto vorbis = poket::music::makeVorbisDecoder();
    assert(mp3 && vorbis);
    check(*mp3, argv[1], argv[2]);
    check(*vorbis, argv[2], argv[1]);
    if (argc == 5) {
        assert(!mp3->open(argv[3]));
        assert(!vorbis->open(argv[4]));
    }
}
