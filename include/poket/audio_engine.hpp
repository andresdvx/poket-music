#pragma once

#include <3ds.h>
#include <atomic>

namespace poket::music {

enum class AudioCommand { None, Tone, Wav, Mp3, Vorbis, TogglePause, SeekBack, SeekForward, Stop, Exit };
enum class AudioState { Idle, Loading, Playing, Paused, Stopped, Error };

struct PlaybackSnapshot {
    AudioState state = AudioState::Idle;
    AudioCommand track = AudioCommand::None;
    const char* detail = nullptr;
    unsigned elapsed = 0;
    unsigned duration = 0;
};

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();
    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    void send(AudioCommand command);
    PlaybackSnapshot snapshot() const;

private:
    void run();
    void publish(const PlaybackSnapshot& snapshot);
    static void onAptEvent(APT_HookType event, void* context);

    LightEvent wake_{};
    aptHookCookie hook_{};
    Thread worker_ = nullptr;
    std::atomic<AudioCommand> command_{AudioCommand::None};
    std::atomic<bool> suspended_{false};
    mutable LightLock snapshotLock_{};
    PlaybackSnapshot snapshot_{};
};

} // namespace poket::music
