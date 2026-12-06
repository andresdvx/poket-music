#pragma once

#include "poket/audio_engine.hpp"
#include "poket/playback.hpp"
#include "poket/state_writer.hpp"
#include <unordered_map>

namespace poket::music {

class PlaybackController {
public:
    PlaybackController(AudioEngine& audio, StateWriter& writer, PlayerData initialData);
    void updateLibrary(std::shared_ptr<const MusicLibrary> library);
    const Track* lookup(std::string_view path) const;
    void start(std::vector<std::string> paths, unsigned selected, unsigned position = 0);
    void jump(unsigned row);
    void skip(bool forward);
    void stop();
    void testSource(AudioCommand command);
    bool resume();
    void update(const PlaybackSnapshot& playback);
    bool changingTrack(const PlaybackSnapshot& playback) const {
        return requested_ && requested_ != playback.file;
    }
    void checkpoint(const PlaybackSnapshot& playback);
    void changeVolume(bool up);
    void toggleShuffle();
    void cycleRepeat();
    void save(SavePart part) { writer_.submit(data, part); }

    PlaybackQueue queue;
    PlayerData data;

private:
    void playCurrent(unsigned position = 0);

    AudioEngine& audio_;
    StateWriter& writer_;
    std::shared_ptr<const MusicLibrary> library_;
    std::unordered_map<std::string_view, const Track*> tracks_;
    std::shared_ptr<const Track> requested_;
    bool started_ = false;
    unsigned failedTracks_ = 0;
    AudioState observed_ = AudioState::Idle;
};

} // namespace poket::music
