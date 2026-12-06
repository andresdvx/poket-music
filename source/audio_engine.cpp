#include "poket/audio_engine.hpp"
#include "poket/wav.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace poket::music {
namespace {

constexpr int channel = 0;
constexpr unsigned framesPerBuffer = 1024;
constexpr unsigned bufferCount = 3;
constexpr unsigned toneRate = 32000;
constexpr char wavPath[] = "sdmc:/Music/test.wav";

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
        next_ = 0;
    }

    s16* writable() {
        auto& buffer = buffers_[next_];
        return busy(buffer) ? nullptr : buffer.data_pcm16;
    }

    bool submit(unsigned frames) {
        auto& buffer = buffers_[next_];
        const auto bytes = frames * channels_ * sizeof(s16);
        if (R_FAILED(DSP_FlushDataCache(buffer.data_pcm16, bytes))) {
            return false;
        }
        buffer.nsamples = frames;
        ndspChnWaveBufAdd(channel, &buffer);
        next_ = (next_ + 1) % bufferCount;
        return true;
    }

    bool drained() const {
        return std::none_of(buffers_.begin(), buffers_.end(), busy);
    }

private:
    static bool busy(const ndspWaveBuf& buffer) {
        const auto status = static_cast<const volatile ndspWaveBuf&>(buffer).status;
        return status == NDSP_WBUF_QUEUED || status == NDSP_WBUF_PLAYING;
    }

    std::array<ndspWaveBuf, bufferCount> buffers_{};
    s16* samples_ = nullptr;
    unsigned channels_ = 0;
    unsigned next_ = 0;
    bool initialized_ = false;
};

unsigned fillTone(s16* pcm, unsigned offset) {
    constexpr unsigned length = 2 * toneRate;
    constexpr unsigned fade = toneRate / 100;
    constexpr float step = 6.28318530718f * 440 / toneRate;
    const auto count = std::min(framesPerBuffer, length - offset);
    for (unsigned index = 0; index < count; ++index) {
        const auto frame = offset + index;
        const auto envelope = std::min({frame, length - 1 - frame, fade});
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
        if (command == AudioCommand::TogglePause) {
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
    WavReader wav;
    NdspAudioOutput output;
    bool active = false;
    bool paused = false;
    bool endOfInput = false;
    bool tone = false;
    unsigned toneOffset = 0;

    const auto finish = [&](const char* status) {
        output.close();
        wav.close();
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
        } else if (command == AudioCommand::Tone || command == AudioCommand::Wav) {
            finish("Loading...");
            tone = command == AudioCommand::Tone;
            toneOffset = 0;
            endOfInput = paused = false;
            if (!tone && !wav.open(wavPath)) {
                status_ = "Error: missing or invalid test.wav.";
            } else if (const char* error = output.open(tone ? 1 : wav.channels(),
                                                       tone ? toneRate : wav.rate())) {
                finish(error);
            } else {
                active = true;
                status_ = tone ? "Playing tone" : "Playing test.wav";
            }
        } else if (command == AudioCommand::TogglePause && active) {
            paused = !paused;
            ndspChnSetPaused(channel, paused);
            status_ = paused ? "Paused" : (tone ? "Playing tone" : "Playing test.wav");
        }

        if (!active || paused || suspended_.load()) {
            LightEvent_Wait(&wake_);
            continue;
        }

        while (!endOfInput) {
            auto* pcm = output.writable();
            if (!pcm) {
                break;
            }
            std::size_t frames = 0;
            if (tone) {
                frames = fillTone(pcm, toneOffset);
                toneOffset += frames;
            } else if (!wav.read(pcm, framesPerBuffer, frames)) {
                finish("Error: failed to read WAV data.");
                break;
            }
            if (!frames) {
                endOfInput = true;
            } else if (!output.submit(frames)) {
                finish("Error: unable to flush PCM buffer.");
                break;
            }
        }
        if (active && endOfInput && output.drained()) {
            finish("Stopped: playback complete");
        }
        LightEvent_WaitTimeout(&wake_, 5'000'000);
    }
}

} // namespace poket::music
