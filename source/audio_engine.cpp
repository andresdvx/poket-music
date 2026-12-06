#include "poket/audio_engine.hpp"
#include "poket/wav.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <new>

namespace poket::music {
namespace {

constexpr int channel = 0;
constexpr unsigned framesPerBuffer = 1024;
constexpr unsigned bufferCount = 3;
constexpr unsigned toneRate = 32000;
constexpr unsigned toneFrames = 2 * toneRate;
constexpr char wavPath[] = "sdmc:/Music/test.wav";
constexpr char mp3Path[] = "sdmc:/Music/test.mp3";
constexpr char vorbisPath[] = "sdmc:/Music/test.ogg";

class NdspAudioOutput {
public:
    ~NdspAudioOutput() { close(); }

    const char* open(unsigned channels, unsigned rate) {
        samples_ = static_cast<s16*>(linearAlloc(bufferCount * framesPerBuffer * 2 * sizeof(s16)));
        if (!samples_) {
            return "Error: out of linear memory.";
        }
        const Result result = ndspInit();
        if (R_FAILED(result)) {
            close();
            return "Error: NDSP init failed.\nCheck /3ds/dspfirm.cdc.";
        }
        initialized_ = true;
        for (unsigned index = 0; index < bufferCount; ++index) {
            buffers_[index].data_pcm16 = samples_ + index * framesPerBuffer * 2;
        }
        channels_ = channels;
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);
        ndspChnSetInterp(channel, NDSP_INTERP_LINEAR);
        ndspChnSetRate(channel, static_cast<float>(rate));
        ndspChnSetFormat(channel, channels == 1 ? NDSP_FORMAT_MONO_PCM16 : NDSP_FORMAT_STEREO_PCM16);
        return nullptr;
    }

    void close() {
        if (initialized_) {
            ndspChnWaveBufClear(channel);
            // End the DSP session before freeing memory it may still reference.
            ndspExit();
            initialized_ = false;
        }
        if (samples_) {
            linearFree(samples_);
            samples_ = nullptr;
        }
        buffers_ = {};
        starts_ = {};
        next_ = 0;
    }

    s16* writable() {
        auto& buffer = buffers_[next_];
        return busy(buffer) ? nullptr : buffer.data_pcm16;
    }

    bool submit(unsigned frames, std::uint64_t firstFrame) {
        auto& buffer = buffers_[next_];
        const auto bytes = frames * channels_ * sizeof(s16);
        if (R_FAILED(DSP_FlushDataCache(buffer.data_pcm16, bytes))) {
            return false;
        }
        buffer.nsamples = frames;
        starts_[next_] = firstFrame;
        ndspChnWaveBufAdd(channel, &buffer);
        next_ = (next_ + 1) % bufferCount;
        return true;
    }

    bool drained() const {
        return std::none_of(buffers_.begin(), buffers_.end(), busy);
    }

    std::uint64_t position(std::uint64_t previous) const {
        const auto sequence = ndspChnGetWaveBufSeq(channel);
        const auto sample = ndspChnGetSamplePos(channel);
        if (!sequence || sequence != ndspChnGetWaveBufSeq(channel)) {
            return previous;
        }
        for (unsigned index = 0; index < bufferCount; ++index) {
            const auto& buffer = buffers_[index];
            if (sequence == buffer.sequence_id && busy(buffer)) {
                return std::max(previous, starts_[index] + std::min(sample, buffer.nsamples));
            }
        }
        return previous;
    }

private:
    static bool busy(const ndspWaveBuf& buffer) {
        const auto status = static_cast<const volatile ndspWaveBuf&>(buffer).status;
        return status == NDSP_WBUF_QUEUED || status == NDSP_WBUF_PLAYING;
    }

    std::array<ndspWaveBuf, bufferCount> buffers_{};
    std::array<std::uint64_t, bufferCount> starts_{};
    s16* samples_ = nullptr;
    unsigned channels_ = 0;
    unsigned next_ = 0;
    bool initialized_ = false;
};

unsigned fillTone(s16* pcm, unsigned offset) {
    constexpr unsigned fade = toneRate / 100;
    constexpr float step = 6.28318530718f * 440 / toneRate;
    const auto count = std::min(framesPerBuffer, toneFrames - offset);
    for (unsigned index = 0; index < count; ++index) {
        const auto frame = offset + index;
        const auto envelope = std::min({frame, toneFrames - 1 - frame, fade});
        pcm[index] = static_cast<s16>(4000.0f * std::sin(step * frame) * envelope / fade);
    }
    return count;
}

} // namespace

AudioEngine::AudioEngine() {
    LightEvent_Init(&wake_, RESET_ONESHOT);
    worker_ = threadCreate([](void* context) { static_cast<AudioEngine*>(context)->run(); },
                           this, 32 * 1024, 0x30, -2, false);
    if (worker_) {
        aptHook(&hook_, onAptEvent, this);
    } else {
        status_ = "Error: audio worker could not start.";
    }
}

AudioEngine::~AudioEngine() {
    if (worker_) {
        aptUnhook(&hook_);
        send(AudioCommand::Exit);
        threadJoin(worker_, std::numeric_limits<u64>::max());
        threadFree(worker_);
    }
}

void AudioEngine::send(AudioCommand command) {
    if (worker_) {
        if (command == AudioCommand::TogglePause || command == AudioCommand::SeekBack ||
            command == AudioCommand::SeekForward) {
            auto pending = AudioCommand::None;
            command_.compare_exchange_strong(pending, command);
        } else {
            command_ = command;
        }
        LightEvent_Signal(&wake_);
    }
}

void AudioEngine::onAptEvent(APT_HookType event, void* context) {
    auto& audio = *static_cast<AudioEngine*>(context);
    if (event == APTHOOK_ONSUSPEND || event == APTHOOK_ONSLEEP) {
        audio.suspended_ = true;
    } else if (event == APTHOOK_ONRESTORE || event == APTHOOK_ONWAKEUP) {
        audio.suspended_ = false;
    }
    LightEvent_Signal(&audio.wake_);
}

void AudioEngine::run() {
    std::unique_ptr<AudioDecoder> decoder;
    NdspAudioOutput output;
    bool active = false;
    bool paused = false;
    bool endOfInput = false;
    unsigned rate = 0;
    unsigned channels = 0;
    std::uint64_t total = 0;
    std::uint64_t decoded = 0;
    std::uint64_t played = 0;
    const char* playing = nullptr;

    const auto finish = [&](const char* status) {
        output.close();
        decoder.reset();
        active = false;
        status_ = status;
    };

    for (;;) {
        const auto command = command_.exchange(AudioCommand::None);
        if (command == AudioCommand::Exit) {
            return;
        }
        if (command == AudioCommand::Stop) {
            finish("Stopped");
            elapsed_ = duration_ = 0;
        } else if (command == AudioCommand::Tone || command == AudioCommand::Wav ||
                   command == AudioCommand::Mp3 || command == AudioCommand::Vorbis) {
            finish("Loading...");
            elapsed_ = duration_ = 0;
            decoded = played = 0;
            endOfInput = paused = false;
            const char* path = nullptr;
            if (command == AudioCommand::Wav) {
                decoder.reset(new (std::nothrow) WavReader);
                path = wavPath;
                playing = "Playing test.wav";
            } else if (command == AudioCommand::Mp3) {
                decoder = makeMp3Decoder();
                path = mp3Path;
                playing = "Playing test.mp3";
            } else if (command == AudioCommand::Vorbis) {
                decoder = makeVorbisDecoder();
                path = vorbisPath;
                playing = "Playing test.ogg";
            } else {
                playing = "Playing tone";
            }
            if (path && (!decoder || !decoder->open(path))) {
                finish("Error: missing or invalid audio file.");
                continue;
            }
            rate = decoder ? decoder->rate() : toneRate;
            channels = decoder ? decoder->channels() : 1;
            total = decoder ? decoder->frames() : toneFrames;
            if (const char* error = output.open(channels, rate)) {
                finish(error);
            } else {
                active = true;
                duration_ = static_cast<unsigned>(total / rate);
                status_ = playing;
            }
        } else if (command == AudioCommand::TogglePause && active) {
            paused = !paused;
            ndspChnSetPaused(channel, paused);
            status_ = paused ? "Paused" : playing;
        } else if (active && (command == AudioCommand::SeekBack ||
                              command == AudioCommand::SeekForward)) {
            played = output.position(played);
            const auto step = std::uint64_t{rate} * 5;
            const auto position = std::min(played, total);
            const auto target = command == AudioCommand::SeekForward
                ? position + std::min(step, total - position)
                : (position > step ? position - step : 0);
            if (target >= total) {
                elapsed_ = duration_.load();
                finish("Stopped: playback complete");
                continue;
            }
            output.close();
            if (decoder && !decoder->seek(target)) {
                finish("Error: audio seek failed.");
                continue;
            }
            if (const char* error = output.open(channels, rate)) {
                finish(error);
                continue;
            }
            ndspChnSetPaused(channel, paused);
            played = decoded = target;
            elapsed_ = static_cast<unsigned>(played / rate);
            endOfInput = false;
        }

        if (!active || paused || suspended_.load()) {
            LightEvent_Wait(&wake_);
            continue;
        }

        played = output.position(played);
        elapsed_ = static_cast<unsigned>(std::min(played, total) / rate);
        while (!endOfInput) {
            auto* pcm = output.writable();
            if (!pcm) {
                break;
            }
            std::size_t frames = 0;
            if (!decoder) {
                frames = fillTone(pcm, static_cast<unsigned>(decoded));
            } else if (!decoder->read(pcm, framesPerBuffer, frames)) {
                finish("Error: failed to decode audio.");
                break;
            }
            if (!frames) {
                endOfInput = true;
            } else if (!output.submit(frames, decoded)) {
                finish("Error: unable to flush PCM buffer.");
                break;
            }
            decoded += frames;
        }
        if (active && endOfInput && output.drained()) {
            elapsed_ = static_cast<unsigned>(std::min(decoded, total) / rate);
            finish("Stopped: playback complete");
        }
        LightEvent_WaitTimeout(&wake_, 5'000'000);
    }
}

} // namespace poket::music
