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
    unsigned selected = order_.empty() ? 0 : order_[cursor_];
    if (enabled && !std::is_sorted(order_.begin(), order_.end())) {
        // Keep edits to the normal order when returning from shuffle.
        std::vector<std::string> reordered;
        reordered.reserve(order_.size());
        for (const auto index : order_) reordered.push_back(std::move(paths_[index]));
        paths_ = std::move(reordered);
        selected = cursor_;
    }
    shuffle_ = enabled;
    arrange(selected);
}

bool PlaybackQueue::append(std::string path) {
    if (paths_.size() >= maxQueueTracks || !validTrackReference(path)) return false;
    order_.push_back(paths_.size());
    paths_.push_back(std::move(path));
    return true;
}

bool PlaybackQueue::playNext(std::string path) {
    if (order_.empty()) return append(std::move(path));
    const auto next = order_.begin() + cursor_ + 1;
    const auto existing = std::find_if(next, order_.end(), [&](unsigned index) {
        return paths_[index] == path;
    });
    if (existing != order_.end()) {
        std::rotate(next, existing, existing + 1);
        return true;
    }
    if (!append(std::move(path))) return false;
    std::rotate(order_.begin() + cursor_ + 1, order_.end() - 1, order_.end());
    return true;
}

bool PlaybackQueue::canMoveUpcoming(unsigned row, bool down) const {
    return row > cursor_ && row < size() && (down ? row + 1 < size() : row - 1 > cursor_);
}

bool PlaybackQueue::moveUpcoming(unsigned row, bool down) {
    if (!canMoveUpcoming(row, down)) return false;
    std::swap(order_[row], order_[down ? row + 1 : row - 1]);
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
