#include "poket/wav.hpp"

#include <cassert>
#include <cstdio>
#include <vector>

using Bytes = std::vector<unsigned char>;
using poket::music::WavReader;

namespace {

void append(Bytes& output, unsigned value, unsigned width) {
    for (unsigned byte = 0; byte < width; ++byte) {
        output.push_back(static_cast<unsigned char>(value >> (byte * 8)));
    }
}

Bytes fixture(unsigned channels, unsigned bits, const Bytes& pcm, unsigned encoding = 1) {
    Bytes wave{'R', 'I', 'F', 'F'};
    append(wave, static_cast<unsigned>(46 + pcm.size() + (pcm.size() % 2)), 4);
    wave.insert(wave.end(), {'W', 'A', 'V', 'E', 'J', 'U', 'N', 'K', 1, 0, 0, 0, 42, 0});
    wave.insert(wave.end(), {'f', 'm', 't', ' ', 16, 0, 0, 0});
    const auto frameSize = channels * bits / 8;
    append(wave, encoding, 2);
    append(wave, channels, 2);
    append(wave, 44100, 4);
    append(wave, 44100 * frameSize, 4);
    append(wave, frameSize, 2);
    append(wave, bits, 2);
    wave.insert(wave.end(), {'d', 'a', 't', 'a'});
    append(wave, static_cast<unsigned>(pcm.size()), 4);
    wave.insert(wave.end(), pcm.begin(), pcm.end());
    if (pcm.size() % 2) {
        wave.push_back(0);
    }
    return wave;
}

struct TempWave {
    const char* path;

    ~TempWave() { std::remove(path); }

    void write(const Bytes& data) const {
        auto* file = std::fopen(path, "wb");
        assert(file);
        const auto written = std::fwrite(data.data(), 1, data.size(), file);
        const auto result = std::fclose(file);
        assert(written == data.size() && result == 0);
    }
};

} // namespace

int main(int argc, char** argv) {
    assert(argc == 2);
    const TempWave file{argv[1]};
    WavReader wav;
    std::int16_t samples[4]{};
    std::size_t frames = 0;

    file.write(fixture(1, 8, {0, 128, 255}));
    assert(wav.open(file.path) && wav.channels() == 1 && wav.rate() == 44100);
    assert(wav.read(samples, 2, frames) && frames == 2 && samples[0] == -32768 && samples[1] == 0);
    assert(wav.read(samples, 2, frames) && frames == 1 && samples[0] == 32512);
    assert(wav.read(samples, 2, frames) && frames == 0);
    assert(wav.frames() == 3 && !wav.seek(4));
    assert(wav.seek(1) && wav.read(samples, 2, frames) && frames == 2);
    assert(samples[0] == 0 && samples[1] == 32512);
    assert(wav.seek(3) && wav.read(samples, 2, frames) && frames == 0);
    wav.close();

    file.write(fixture(2, 16, {0, 128, 255, 127, 1, 0, 255, 255}));
    assert(wav.open(file.path) && wav.channels() == 2);
    assert(wav.read(samples, 2, frames) && frames == 2);
    assert(samples[0] == -32768 && samples[1] == 32767 && samples[2] == 1 && samples[3] == -1);
    wav.close();

    file.write(fixture(1, 24, {42, 0, 128, 1, 255, 127}));
    assert(wav.open(file.path) && wav.read(samples, 2, frames) && frames == 2);
    assert(samples[0] == -32768 && samples[1] == 32767);
    wav.close();

    file.write(fixture(1, 32, {42, 42, 0, 128, 1, 1, 255, 127}));
    assert(wav.open(file.path) && wav.read(samples, 2, frames) && frames == 2);
    assert(samples[0] == -32768 && samples[1] == 32767);
    wav.close();

    file.write(fixture(1, 32, {0, 0, 0, 0}, 3));
    assert(!wav.open(file.path));
    file.write(fixture(2, 16, {0, 0, 0}));
    assert(!wav.open(file.path));
    auto truncated = fixture(1, 16, {0, 0});
    truncated.pop_back();
    file.write(truncated);
    assert(!wav.open(file.path));
    file.write({'R', 'I', 'F', 'F'});
    assert(!wav.open(file.path));
    assert(!wav.read(samples, 2, frames));
}
