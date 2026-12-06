#pragma once

#include <3ds.h>
#include <atomic>
#include <memory>
#include "poket/library.hpp"

namespace poket::music {

enum class AudioCommand { None, Tone, Wav, Mp3, Vorbis, File, TogglePause, SeekBack, SeekForward, Stop, Exit };
enum class AudioState { Idle, Loading, Playing, Paused, Stopped, Error };

struct PlaybackSnapshot {
    AudioState state = AudioState::Idle;
    AudioCommand track = AudioCommand::None;
    const char* detail = nullptr;
    unsigned elapsed = 0;
    unsigned duration = 0;
    std::shared_ptr<const Track> file;
};

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();
    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    void send(AudioCommand command);
    void play(std::shared_ptr<const Track> track);
    PlaybackSnapshot snapshot() const;

private:
    void run();
    void publish(const PlaybackSnapshot& snapshot);
    static void onAptEvent(APT_HookType event, void* context);

    LightEvent wake_{};
    aptHookCookie hook_{};
    Thread worker_ = nullptr;
    LightLock commandLock_{};
    AudioCommand command_ = AudioCommand::None;
    std::shared_ptr<const Track> pendingTrack_;
    std::atomic<bool> suspended_{false};
    mutable LightLock snapshotLock_{};
    PlaybackSnapshot snapshot_{};
};

} // namespace poket::music
