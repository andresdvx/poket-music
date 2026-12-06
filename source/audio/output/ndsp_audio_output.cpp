#include "ndsp_audio_output.hpp"

#include <algorithm>

namespace poket::music {
namespace {
constexpr int channel = 0;
}

NdspAudioOutput::~NdspAudioOutput() { close(); }

const char* NdspAudioOutput::open(unsigned channels, unsigned rate) {
    samples_ = static_cast<s16*>(linearAlloc(bufferCount * framesPerBuffer * 2 * sizeof(s16)));
    if (!samples_) return "Error: out of linear memory.";
    if (R_FAILED(ndspInit())) {
        close();
        return "Error: NDSP init failed.\nCheck /3ds/dspfirm.cdc.";
    }
    initialized_ = true;
    for (unsigned index = 0; index < bufferCount; ++index) {
        buffers_[index].wave.data_pcm16 = samples_ + index * framesPerBuffer * 2;
    }
    channels_ = channels;
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnSetInterp(channel, NDSP_INTERP_LINEAR);
    ndspChnSetRate(channel, static_cast<float>(rate));
    ndspChnSetFormat(channel, channels == 1 ? NDSP_FORMAT_MONO_PCM16 : NDSP_FORMAT_STEREO_PCM16);
    return nullptr;
}

void NdspAudioOutput::close() {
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

void NdspAudioOutput::pause(bool paused) { ndspChnSetPaused(channel, paused); }
void NdspAudioOutput::volume(unsigned percent) { ndspSetMasterVol(percent / 100.0f); }

s16* NdspAudioOutput::writable() {
    auto& buffer = buffers_[next_];
    return buffer.busy() ? nullptr : buffer.wave.data_pcm16;
}

bool NdspAudioOutput::submit(unsigned frames, std::uint64_t firstFrame) {
    auto& buffer = buffers_[next_];
    const auto bytes = frames * channels_ * sizeof(s16);
    if (R_FAILED(DSP_FlushDataCache(buffer.wave.data_pcm16, bytes))) return false;
    buffer.wave.nsamples = frames;
    buffer.firstFrame = firstFrame;
    ndspChnWaveBufAdd(channel, &buffer.wave);
    next_ = (next_ + 1) % bufferCount;
    return true;
}

bool NdspAudioOutput::drained() const {
    return std::none_of(buffers_.begin(), buffers_.end(), [](const auto& buffer) { return buffer.busy(); });
}

NdspAudioOutput::Position NdspAudioOutput::position() const {
    const auto sequence = ndspChnGetWaveBufSeq(channel);
    const auto sample = ndspChnGetSamplePos(channel);
    if (!sequence || sequence != ndspChnGetWaveBufSeq(channel)) return {};
    for (const auto& buffer : buffers_) {
        const auto& wave = buffer.wave;
        if (sequence == wave.sequence_id && buffer.busy()) {
            const auto offset = std::min(sample, wave.nsamples);
            return {wave.data_pcm16, wave.nsamples, offset, buffer.firstFrame + offset};
        }
    }
    return {};
}

} // namespace poket::music
