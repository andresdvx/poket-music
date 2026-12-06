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
    LightLock_Init(&snapshotLock_);
    LightLock_Init(&commandLock_);
    worker_ = threadCreate([](void* context) { static_cast<AudioEngine*>(context)->run(); },
                           this, 32 * 1024, 0x30, -2, false);
    if (worker_) {
        aptHook(&hook_, onAptEvent, this);
    } else {
        PlaybackSnapshot error;
        error.state = AudioState::Error;
        error.detail = "Audio worker could not start.";
        publish(error);
    }
}

PlaybackSnapshot AudioEngine::snapshot() const {
    LightLock_Lock(&snapshotLock_);
    const auto value = snapshot_;
    LightLock_Unlock(&snapshotLock_);
    return value;
}

void AudioEngine::publish(const PlaybackSnapshot& snapshot) {
    LightLock_Lock(&snapshotLock_);
    snapshot_ = snapshot;
    LightLock_Unlock(&snapshotLock_);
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
        LightLock_Lock(&commandLock_);
        if (command == AudioCommand::TogglePause || command == AudioCommand::SeekBack ||
            command == AudioCommand::SeekForward) {
            if (command_ == AudioCommand::None) command_ = command;
        } else {
            command_ = command;
            pendingTrack_.reset();
        }
        LightLock_Unlock(&commandLock_);
        LightEvent_Signal(&wake_);
    }
}

void AudioEngine::play(std::shared_ptr<const Track> track, unsigned resumeSeconds) {
    if (worker_ && track) {
        LightLock_Lock(&commandLock_);
        command_ = AudioCommand::File;
        pendingTrack_ = std::move(track);
        pendingPosition_ = resumeSeconds;
        LightLock_Unlock(&commandLock_);
        LightEvent_Signal(&wake_);
    }
}

void AudioEngine::setVolume(unsigned percent) {
    volume_ = std::min(percent, 100U);
    if (worker_) LightEvent_Signal(&wake_);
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
    unsigned currentVolume = 100;
    unsigned rate = 0;
    unsigned channels = 0;
    std::uint64_t total = 0;
    std::uint64_t decoded = 0;
    std::uint64_t played = 0;
    PlaybackSnapshot view;

    const auto report = [&](AudioState state, const char* detail = nullptr) {
        view.state = state;
        view.detail = detail;
        publish(view);
    };
    const auto finish = [&](AudioState state, const char* detail = nullptr, AudioEnd end = AudioEnd::None) {
        output.close();
        decoder.reset();
        active = false;
        view.end = end;
        report(state, detail);
    };

    for (;;) {
        LightLock_Lock(&commandLock_);
        const auto command = command_;
        command_ = AudioCommand::None;
        auto requested = std::move(pendingTrack_);
        const auto resumeSeconds = pendingPosition_;
        LightLock_Unlock(&commandLock_);
        if (command == AudioCommand::Exit) {
            return;
        }
        if (command == AudioCommand::Stop) {
            view.elapsed = view.duration = 0;
            finish(AudioState::Stopped);
        } else if (command == AudioCommand::Tone || command == AudioCommand::Wav ||
                   command == AudioCommand::Mp3 || command == AudioCommand::Vorbis ||
                   (command == AudioCommand::File && requested)) {
            view = {};
            view.track = command;
            view.file = std::move(requested);
            finish(AudioState::Loading);
            decoded = played = 0;
            endOfInput = paused = false;
            const char* path = nullptr;
            if (view.file) {
                path = view.file->path.c_str();
                switch (trackFormat(path)) {
                    case TrackFormat::Wav: decoder.reset(new (std::nothrow) WavReader); break;
                    case TrackFormat::Mp3: decoder = makeMp3Decoder(); break;
                    case TrackFormat::Vorbis: decoder = makeVorbisDecoder(); break;
                    case TrackFormat::Unsupported: break;
                }
            } else if (command == AudioCommand::Wav) {
                decoder.reset(new (std::nothrow) WavReader);
                path = wavPath;
            } else if (command == AudioCommand::Mp3) {
                decoder = makeMp3Decoder();
                path = mp3Path;
            } else if (command == AudioCommand::Vorbis) {
                decoder = makeVorbisDecoder();
                path = vorbisPath;
            }
            if (path && (!decoder || !decoder->open(path))) {
                finish(AudioState::Error, "Missing or invalid audio file.", AudioEnd::InvalidFile);
                continue;
            }
            rate = decoder ? decoder->rate() : toneRate;
            channels = decoder ? decoder->channels() : 1;
            total = decoder ? decoder->frames() : toneFrames;
            if (view.file && decoder && resumeSeconds) {
                const auto resume = std::uint64_t{resumeSeconds} * rate;
                if (resume < total && decoder->seek(resume)) {
                    decoded = played = resume;
                    view.elapsed = resumeSeconds;
                } else if (!decoder->seek(0)) {
                    finish(AudioState::Error, "Audio seek failed.", AudioEnd::InvalidFile);
                    continue;
                }
            }
            if (const char* error = output.open(channels, rate)) {
                finish(AudioState::Error, error);
            } else {
                active = true;
                currentVolume = volume_.load();
                ndspSetMasterVol(currentVolume / 100.0f);
                view.duration = static_cast<unsigned>(total / rate);
                report(AudioState::Playing);
            }
        } else if (command == AudioCommand::TogglePause && active) {
            paused = !paused;
            ndspChnSetPaused(channel, paused);
            report(paused ? AudioState::Paused : AudioState::Playing);
        } else if (active && (command == AudioCommand::SeekBack ||
                              command == AudioCommand::SeekForward)) {
            played = output.position(played);
            const auto step = std::uint64_t{rate} * 5;
            const auto position = std::min(played, total);
            const auto target = command == AudioCommand::SeekForward
                ? position + std::min(step, total - position)
                : (position > step ? position - step : 0);
            if (target >= total) {
                view.elapsed = view.duration;
                finish(AudioState::Stopped, "Playback complete", AudioEnd::Completed);
                continue;
            }
            output.close();
            if (decoder && !decoder->seek(target)) {
                finish(AudioState::Error, "Audio seek failed.");
                continue;
            }
            if (const char* error = output.open(channels, rate)) {
                finish(AudioState::Error, error);
                continue;
            }
            ndspChnSetPaused(channel, paused);
            currentVolume = volume_.load();
            ndspSetMasterVol(currentVolume / 100.0f);
            played = decoded = target;
            view.elapsed = static_cast<unsigned>(played / rate);
            publish(view);
            endOfInput = false;
        }

        if (active && currentVolume != volume_.load()) {
            currentVolume = volume_.load();
            ndspSetMasterVol(currentVolume / 100.0f);
        }
        if (!active || paused || suspended_.load()) {
            LightEvent_Wait(&wake_);
            continue;
        }

        played = output.position(played);
        const auto elapsed = static_cast<unsigned>(std::min(played, total) / rate);
        if (view.elapsed != elapsed) {
            view.elapsed = elapsed;
            publish(view);
        }
        while (!endOfInput) {
            auto* pcm = output.writable();
            if (!pcm) {
                break;
            }
            std::size_t frames = 0;
            if (!decoder) {
                frames = fillTone(pcm, static_cast<unsigned>(decoded));
            } else if (!decoder->read(pcm, framesPerBuffer, frames)) {
                finish(AudioState::Error, "Failed to decode audio.", AudioEnd::InvalidFile);
                break;
            }
            if (!frames) {
                endOfInput = true;
            } else if (!output.submit(frames, decoded)) {
                finish(AudioState::Error, "Unable to flush PCM buffer.");
                break;
            }
            decoded += frames;
        }
        if (active && endOfInput && output.drained()) {
            view.elapsed = static_cast<unsigned>(std::min(decoded, total) / rate);
            finish(AudioState::Stopped, "Playback complete", AudioEnd::Completed);
        }
        LightEvent_WaitTimeout(&wake_, 5'000'000);
    }
}

} // namespace poket::music
