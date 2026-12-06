#pragma once

#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <vector>
#include "poket/appearance.hpp"

namespace poket::music {

enum class RepeatMode { Off, One, All };
enum class Advance { Manual, Completed, InvalidFile };
inline constexpr unsigned maxQueueTracks = 5000;
inline constexpr unsigned maxPlaylists = 64;
inline constexpr unsigned maxPlaylistTracks = 500;
inline constexpr unsigned maxPlaylistReferences = 5000;
inline constexpr unsigned maxHistory = 100;

class PlaybackQueue {
public:
    explicit PlaybackQueue(std::uint32_t seed);
    void replace(std::vector<std::string> paths, unsigned selected);
    bool append(std::string path);
    bool playNext(std::string path);
    bool canMoveUpcoming(unsigned row, bool down) const;
    bool moveUpcoming(unsigned row, bool down);
    bool select(unsigned row);
    bool next(Advance reason);
    bool previous();
    void setShuffle(bool enabled);
    void setRepeat(RepeatMode repeat) { repeat_ = repeat; }
    bool shuffle() const { return shuffle_; }
    RepeatMode repeat() const { return repeat_; }
    unsigned size() const { return static_cast<unsigned>(order_.size()); }
    unsigned cursor() const { return cursor_; }
    const std::string* current() const { return path(cursor_); }
    const std::string* path(unsigned row) const;

private:
    void arrange(unsigned selected);
    std::vector<std::string> paths_;
    std::vector<unsigned> order_;
    std::mt19937 random_;
    unsigned cursor_ = 0;
    bool shuffle_ = false;
    RepeatMode repeat_ = RepeatMode::Off;
};

struct Playlist {
    std::string name;
    std::vector<std::string> tracks;
};

struct HistoryEntry {
    std::string path;
    std::string title;
    std::uint64_t playedAt = 0;
};

struct PlayerSettings {
    unsigned volume = 100;
    bool lightTheme = false;
    bool shuffle = false;
    RepeatMode repeat = RepeatMode::Off;
    std::string lastPath;
    unsigned lastPosition = 0;
    AccentColor accent = AccentColor::Peach;
    PlayerDisplay display = PlayerDisplay::Cover;
    bool playWithLidClosed = true;
};

struct PlayerData {
    PlayerSettings settings;
    std::vector<Playlist> playlists;
    std::vector<HistoryEntry> history;
};

bool validTrackReference(std::string_view path);
bool renamePlaylist(std::vector<Playlist>& lists, std::optional<unsigned> index, std::string name);
bool appendToPlaylist(std::vector<Playlist>& lists, unsigned index, std::string path);
bool removePlaylistTrack(Playlist& list, unsigned index);
bool movePlaylistTrack(Playlist& list, unsigned index, bool forward);
void recordHistory(std::vector<HistoryEntry>& history, HistoryEntry entry);

} // namespace poket::music
