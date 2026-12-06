#include "poket/playback.hpp"
#include "poket/library.hpp"

#include <algorithm>
#include <numeric>

namespace poket::music {

PlaybackQueue::PlaybackQueue(std::uint32_t seed) : random_(seed) {}

void PlaybackQueue::replace(std::vector<std::string> paths, unsigned selected) {
    if (paths.size() > maxQueueTracks) paths.resize(maxQueueTracks);
    paths_ = std::move(paths);
    arrange(paths_.empty() ? 0 : std::min<unsigned>(selected, paths_.size() - 1));
}

void PlaybackQueue::arrange(unsigned selected) {
    order_.resize(paths_.size());
    std::iota(order_.begin(), order_.end(), 0);
    cursor_ = selected;
    if (shuffle_ && !order_.empty()) {
        std::swap(order_.front(), order_[selected]);
        std::shuffle(order_.begin() + 1, order_.end(), random_);
        cursor_ = 0;
    }
}

void PlaybackQueue::setShuffle(bool enabled) {
    if (shuffle_ == enabled) return;
    const unsigned selected = order_.empty() ? 0 : order_[cursor_];
    shuffle_ = enabled;
    arrange(selected);
}

bool PlaybackQueue::append(std::string path) {
    if (paths_.size() >= maxQueueTracks || !validTrackReference(path)) return false;
    order_.push_back(paths_.size());
    paths_.push_back(std::move(path));
    return true;
}

const std::string* PlaybackQueue::path(unsigned row) const {
    return row < order_.size() ? &paths_[order_[row]] : nullptr;
}

bool PlaybackQueue::select(unsigned row) {
    if (row >= size()) return false;
    cursor_ = row;
    return true;
}

bool PlaybackQueue::next(Advance reason) {
    if (order_.empty()) return false;
    if (reason == Advance::Completed && repeat_ == RepeatMode::One) return true;
    if (cursor_ + 1 < size()) return select(cursor_ + 1);
    if (repeat_ != RepeatMode::All) return false;
    return select(0);
}

bool PlaybackQueue::previous() {
    if (cursor_ > 0) return select(cursor_ - 1);
    return repeat_ == RepeatMode::All && !order_.empty() && select(size() - 1);
}

bool validTrackReference(std::string_view path) {
    return validMusicRoot(path) && trackFormat(path) != TrackFormat::Unsupported;
}

} // namespace poket::music
