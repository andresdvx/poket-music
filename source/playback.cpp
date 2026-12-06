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

bool renamePlaylist(std::vector<Playlist>& lists, std::optional<unsigned> index, std::string name) {
    const auto first = name.find_first_not_of(' ');
    const auto last = name.find_last_not_of(' ');
    if (first == name.npos || name.find_first_of("\r\n\t") != name.npos ||
        name.find('\0') != name.npos || name.size() > 96 ||
        (index && *index >= lists.size()) || (!index && lists.size() >= maxPlaylists)) return false;
    name = name.substr(first, last - first + 1);
    const auto key = foldText(name);
    for (unsigned i = 0; i < lists.size(); ++i) {
        if (index != i && foldText(lists[i].name) == key) return false;
    }
    if (index) lists[*index].name = std::move(name);
    else lists.push_back({std::move(name), {}});
    return true;
}

bool appendToPlaylist(std::vector<Playlist>& lists, unsigned index, std::string path) {
    if (index >= lists.size() || !validTrackReference(path) ||
        lists[index].tracks.size() >= maxPlaylistTracks) return false;
    std::size_t references = 0;
    for (const auto& list : lists) references += list.tracks.size();
    if (references >= maxPlaylistReferences) return false;
    lists[index].tracks.push_back(std::move(path));
    return true;
}

bool removePlaylistTrack(Playlist& list, unsigned index) {
    if (index >= list.tracks.size()) return false;
    list.tracks.erase(list.tracks.begin() + index);
    return true;
}

bool movePlaylistTrack(Playlist& list, unsigned index, bool forward) {
    if (index >= list.tracks.size() || (forward ? index + 1 >= list.tracks.size() : index == 0)) return false;
    const auto other = forward ? index + 1 : index - 1;
    std::swap(list.tracks[index], list.tracks[other]);
    return true;
}

void recordHistory(std::vector<HistoryEntry>& history, HistoryEntry entry) {
    history.insert(history.begin(), std::move(entry));
    if (history.size() > maxHistory) history.resize(maxHistory);
}

} // namespace poket::music
