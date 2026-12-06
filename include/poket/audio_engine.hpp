#pragma once

#include <3ds.h>
#include <atomic>

namespace poket::music {

enum class AudioCommand { None, Tone, Wav, Mp3, Vorbis, TogglePause, SeekBack, SeekForward, Stop, Exit };

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();
    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    void send(AudioCommand command);
    const char* status() const { return status_.load(); }
    unsigned elapsed() const { return elapsed_.load(); }
    unsigned duration() const { return duration_.load(); }

private:
    void run();
    static void onAptEvent(APT_HookType event, void* context);

    LightEvent wake_{};
    aptHookCookie hook_{};
    Thread worker_ = nullptr;
    std::atomic<AudioCommand> command_{AudioCommand::None};
    std::atomic<bool> suspended_{false};
    std::atomic<const char*> status_{"Idle"};
    std::atomic<unsigned> elapsed_{0};
    std::atomic<unsigned> duration_{0};
};

} // namespace poket::music
