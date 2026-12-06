#include "poket/playback.hpp"

#include "poket/library.hpp"

namespace poket::music {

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

} // namespace poket::music
