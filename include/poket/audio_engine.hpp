#pragma once

#include <3ds.h>
#include <atomic>

namespace poket::music {

enum class AudioCommand { None, Tone, Wav, TogglePause, Stop, Exit };

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();
    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    void send(AudioCommand command);
    const char* status() const { return status_.load(); }

private:
    void run();
    static void onAptEvent(APT_HookType event, void* context);

    LightEvent wake_{};
    aptHookCookie hook_{};
    Thread worker_ = nullptr;
    std::atomic<AudioCommand> command_{AudioCommand::None};
    std::atomic<bool> suspended_{false};
    std::atomic<const char*> status_{"Idle"};
};

} // namespace poket::music
