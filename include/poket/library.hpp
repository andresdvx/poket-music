#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace poket::music {

enum class TrackFormat { Unsupported, Wav, Mp3, Vorbis };
TrackFormat trackFormat(std::string_view path);
std::string_view fileName(std::string_view path);
std::string parentFolder(std::string_view path);
std::string foldText(std::string_view text);

struct Track {
    std::string path;
    std::string title;
    std::string artist;
    std::string album;
    std::string genre;
    std::uint64_t bytes = 0;
    std::uint64_t stamp = 0;
    unsigned duration = 0;
    unsigned number = 0;
};

struct MusicLibrary {
    std::string root;
    std::vector<std::string> folders;
    std::vector<Track> tracks;
    unsigned reused = 0;
    bool available = false;
    bool limited = false;
    bool cacheSaved = false;
};

struct ScanProgress {
    unsigned tracks = 0;
    unsigned folders = 0;
    bool saving = false;
};

inline constexpr char defaultMusicRoot[] = "sdmc:/Music";
inline constexpr char appDataRoot[] = "sdmc:/3ds/poket-music";
inline constexpr unsigned coverSide = 128;
using CoverPixels = std::array<std::uint16_t, coverSide * coverSide>;

bool validMusicRoot(std::string_view path);
std::string loadMusicRoot(const std::string& appRoot);
bool saveMusicRoot(const std::string& appRoot, const std::string& root);
MusicLibrary scanMusic(const std::string& root, const std::string& appRoot,
                       const std::function<bool()>& cancelled = {},
                       const std::function<void(ScanProgress)>& progress = {});
void readTrackMetadata(Track& track);
bool loadCover(const Track& track, const std::string& appRoot, CoverPixels& pixels);
bool saveLibraryCatalogue(const MusicLibrary& library, const std::string& appRoot);
bool hasLibraryCatalogue(const std::string& root, const std::string& appRoot);

} // namespace poket::music
