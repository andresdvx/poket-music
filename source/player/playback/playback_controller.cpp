#include "poket/playback_controller.hpp"

#include <algorithm>
#include <ctime>

namespace poket::music {

PlaybackController::PlaybackController(AudioEngine& audio, StateWriter& writer, PlayerData initialData)
    : queue(static_cast<std::uint32_t>(svcGetSystemTick())),
      data(std::move(initialData)), audio_(audio), writer_(writer) {
    audio_.setVolume(data.settings.volume);
    queue.setShuffle(data.settings.shuffle);
    queue.setRepeat(data.settings.repeat);
}

void PlaybackController::updateLibrary(std::shared_ptr<const MusicLibrary> library) {
    if (library_ == library) return;
    tracks_.clear();
    library_ = std::move(library);
    if (library_) {
        tracks_.reserve(library_->tracks.size());
        for (const auto& track : library_->tracks) tracks_.emplace(track.path, &track);
    }
}

const Track* PlaybackController::lookup(std::string_view path) const {
    const auto found = tracks_.find(path);
    return found == tracks_.end() ? nullptr : found->second;
}

void PlaybackController::start(std::vector<std::string> paths, unsigned selected, unsigned position) {
    queue.replace(std::move(paths), selected);
    failedTracks_ = 0;
    playCurrent(position);
}

void PlaybackController::playCurrent(unsigned position) {
    const auto* path = queue.current();
    if (!path) return;
    auto track = std::make_shared<Track>();
    if (const auto* catalogued = lookup(*path)) {
        *track = *catalogued;
    } else {
        track->path = *path;
        track->title = fileName(*path);
    }
    requested_ = std::move(track);
    started_ = false;
    observed_ = AudioState::Idle;
    audio_.play(requested_, position);
}

void PlaybackController::jump(unsigned row) {
    if (!queue.select(row)) return;
    failedTracks_ = 0;
    playCurrent();
}

void PlaybackController::skip(bool forward) {
    if (forward ? queue.next(Advance::Manual) : queue.previous()) {
        failedTracks_ = 0;
        playCurrent();
    }
}

void PlaybackController::stop() {
    if (requested_) checkpoint(audio_.snapshot());
    requested_.reset();
    audio_.send(AudioCommand::Stop);
}

void PlaybackController::testSource(AudioCommand command) {
    if (requested_) checkpoint(audio_.snapshot());
    requested_.reset();
    audio_.send(command);
}

bool PlaybackController::resume() {
    if (requested_) return true;
    if (queue.current()) {
        failedTracks_ = 0;
        playCurrent(*queue.current() == data.settings.lastPath ? data.settings.lastPosition : 0);
        return true;
    }
    if (data.settings.lastPath.empty()) return false;
    start({data.settings.lastPath}, 0, data.settings.lastPosition);
    return true;
}

void PlaybackController::checkpoint(const PlaybackSnapshot& playback) {
    if (requested_ && playback.file == requested_ &&
        (playback.state == AudioState::Playing || playback.state == AudioState::Paused)) {
        data.settings.lastPath = requested_->path;
        data.settings.lastPosition = playback.elapsed;
        save(SavePart::Settings);
    }
}

void PlaybackController::update(const PlaybackSnapshot& playback) {
    if (!requested_ || playback.file != requested_) return;
    if (playback.state == AudioState::Playing || playback.state == AudioState::Paused) {
        if (!started_) {
            started_ = true;
            const auto now = std::time(nullptr);
            recordHistory(data.history, {requested_->path, requested_->title,
                          now > 0 ? static_cast<std::uint64_t>(now) : 0});
            save(SavePart::History);
            checkpoint(playback);
        } else if (playback.state != observed_ ||
                   playback.elapsed >= data.settings.lastPosition + 15ULL ||
                   playback.elapsed + 5ULL < data.settings.lastPosition) {
            checkpoint(playback);
        }
    }
    observed_ = playback.state;
    if (playback.end == AudioEnd::Completed) {
        failedTracks_ = 0;
        data.settings.lastPosition = 0;
        save(SavePart::Settings);
        if (queue.next(Advance::Completed)) playCurrent();
        else requested_.reset();
    } else if (playback.end == AudioEnd::InvalidFile) {
        if (++failedTracks_ < queue.size() && queue.next(Advance::InvalidFile)) playCurrent();
        else requested_.reset();
    } else if (playback.state == AudioState::Error) {
        requested_.reset();
    }
}

void PlaybackController::changeVolume(bool up) {
    const auto volume = static_cast<int>(data.settings.volume) + (up ? 10 : -10);
    data.settings.volume = std::clamp(volume, 0, 100);
    audio_.setVolume(data.settings.volume);
    save(SavePart::Settings);
}

void PlaybackController::toggleShuffle() {
    data.settings.shuffle = !queue.shuffle();
    queue.setShuffle(data.settings.shuffle);
    save(SavePart::Settings);
}

void PlaybackController::cycleRepeat() {
    data.settings.repeat = static_cast<RepeatMode>((static_cast<unsigned>(queue.repeat()) + 1) % 3);
    queue.setRepeat(data.settings.repeat);
    save(SavePart::Settings);
}

} // namespace poket::music
