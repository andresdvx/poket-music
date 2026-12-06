#include "poket/library.hpp"
#include "core/filesystem/file_handle.hpp"
#include "core/filesystem/file_stamp.hpp"
#include "storage/safe_write.hpp"

#include <algorithm>
#include <dirent.h>
#include <memory>
#include <unordered_map>

namespace poket::music {
namespace {

constexpr unsigned maxTracks = 5000;
constexpr unsigned maxFolders = 2000;
constexpr unsigned maxPath = 1000;
constexpr unsigned maxTag = 300;
constexpr std::uint32_t cacheVersion = 0x314C4D50;
using Index = std::unordered_map<std::string, Track>;

template <class T>
bool value(std::FILE* file, T& field, bool writing) {
    return (writing ? std::fwrite(&field, sizeof(field), 1, file)
                    : std::fread(&field, sizeof(field), 1, file)) == 1;
}

bool text(std::FILE* file, std::string& field, unsigned limit, bool writing) {
    auto size = static_cast<std::uint16_t>(field.size());
    if (!value(file, size, writing) || size > limit) return false;
    if (!writing) field.resize(size);
    return (writing ? std::fwrite(field.data(), 1, size, file)
                    : std::fread(field.data(), 1, size, file)) == size;
}

bool record(std::FILE* file, Track& track, bool writing) {
    return text(file, track.path, maxPath, writing) && text(file, track.title, maxTag, writing) &&
           text(file, track.artist, maxTag, writing) && text(file, track.album, maxTag, writing) &&
           text(file, track.genre, maxTag, writing) && value(file, track.bytes, writing) &&
           value(file, track.stamp, writing) && value(file, track.duration, writing) &&
           value(file, track.number, writing);
}

bool readIndex(const std::string& path, Index& index) {
    auto file = openInput(path.c_str());
    std::uint32_t version = 0, count = 0;
    if (!file || !value(file.get(), version, false) || version != cacheVersion ||
        !value(file.get(), count, false) || count > maxTracks) return false;
    for (unsigned i = 0; i < count; ++i) {
        Track track;
        if (!record(file.get(), track, false)) return false;
        const auto key = track.path;
        index.emplace(key, std::move(track));
    }
    return true;
}

void walk(MusicLibrary& library, Index& index, const std::string& folder, unsigned depth,
          const std::function<bool()>& cancelled, const std::function<void()>& report) {
    if (cancelled && cancelled()) return;
    if (depth > 24 || library.folders.size() == maxFolders) {
        library.limited = true;
        return;
    }
    DIR* dir = opendir(folder.c_str());
    if (!dir) return;
    if (depth == 0) library.available = true;
    library.folders.push_back(folder);
    report();
    while (const auto* entry = readdir(dir)) {
        if (cancelled && cancelled()) break;
        if (entry->d_name[0] == '.') continue;
        const auto path = folder + (folder.back() == '/' ? "" : "/") + entry->d_name;
        if (path.size() > maxPath) {
            library.limited = true;
            continue;
        }
        const auto format = trackFormat(path);
#ifdef _DIRENT_HAVE_D_TYPE
        if (entry->d_type == DT_DIR) {
            walk(library, index, path, depth + 1, cancelled, report);
            continue;
        }
        if (entry->d_type != DT_UNKNOWN &&
            (entry->d_type != DT_REG || format == TrackFormat::Unsupported)) continue;
#endif
        struct stat info{};
#ifdef __3DS__
        if (stat(path.c_str(), &info)) continue;
#else
        if (lstat(path.c_str(), &info)) continue;
#endif
        if (S_ISDIR(info.st_mode)) {
            walk(library, index, path, depth + 1, cancelled, report);
        } else if (S_ISREG(info.st_mode) && format != TrackFormat::Unsupported) {
            if (library.tracks.size() == maxTracks) {
                library.limited = true;
                continue;
            }
            auto cached = index.find(path);
            std::uint64_t stamp = 0;
            const bool identified = fileStamp(path, info, stamp);
            if (identified && cached != index.end() &&
                cached->second.bytes == static_cast<std::uint64_t>(info.st_size) &&
                cached->second.stamp == stamp) {
                library.tracks.push_back(std::move(cached->second));
                ++library.reused;
            } else {
                Track track;
                track.path = path;
                track.bytes = info.st_size;
                track.stamp = identified ? stamp : 0;
                readTrackMetadata(track);
                library.tracks.push_back(std::move(track));
            }
            report();
        }
    }
    closedir(dir);
}

} // namespace

std::string_view fileName(std::string_view path) {
    const auto slash = path.find_last_of('/');
    return path.substr(slash == path.npos ? 0 : slash + 1);
}

std::string parentFolder(std::string_view path) {
    const auto slash = path.find_last_of('/');
    if (slash == path.npos) return {};
    return std::string(path.substr(0, slash == 0 || path[slash - 1] == ':' ? slash + 1 : slash));
}

namespace {

unsigned foldedByte(std::string_view text, std::size_t index) {
    const auto byte = static_cast<unsigned char>(text[index]);
    if (byte >= 'A' && byte <= 'Z') return byte + ('a' - 'A');
    if (index && static_cast<unsigned char>(text[index - 1]) == 0xc3 &&
        byte >= 0x80 && byte <= 0x9e && byte != 0x97) return byte + 0x20;
    return byte;
}

int compareTitles(std::string_view left, std::string_view right) {
    const auto limit = std::min(left.size(), right.size());
    for (std::size_t i = 0; i < limit; ++i) {
        const auto a = foldedByte(left, i), b = foldedByte(right, i);
        if (a != b) return a < b ? -1 : 1;
    }
    return left.size() == right.size() ? 0 : left.size() < right.size() ? -1 : 1;
}

} // namespace

std::string foldText(std::string_view text) {
    std::string result(text);
    for (std::size_t i = 0; i < result.size(); ++i) result[i] = static_cast<char>(foldedByte(text, i));
    return result;
}

TrackFormat trackFormat(std::string_view path) {
    const auto name = fileName(path);
    const auto dot = name.find_last_of('.');
    if (dot == name.npos) return TrackFormat::Unsupported;
    const auto extension = foldText(name.substr(dot));
    if (extension == ".wav") return TrackFormat::Wav;
    if (extension == ".mp3") return TrackFormat::Mp3;
    if (extension == ".ogg" || extension == ".oga") return TrackFormat::Vorbis;
    return TrackFormat::Unsupported;
}

bool validMusicRoot(std::string_view path) {
    if (path.substr(0, 6) != "sdmc:/" || path.size() > maxPath ||
        path.find_first_of("\\\r\n") != path.npos || path.find('\0') != path.npos) return false;
    for (std::size_t start = 6; start < path.size();) {
        const auto end = path.find('/', start);
        const auto part = path.substr(start, end == path.npos ? path.npos : end - start);
        if (part.empty() || part == "." || part == ".." || part.find(':') != part.npos) return false;
        if (end == path.npos) break;
        start = end + 1;
    }
    return true;
}

std::string loadMusicRoot(const std::string& appRoot) {
    const auto path = appRoot + "/config/music-root.txt";
    auto file = openInput(path.c_str());
    if (!file) file.reset(std::fopen((path + ".bak").c_str(), "rb"));
    char buffer[maxPath + 2]{};
    if (!file || !std::fgets(buffer, sizeof(buffer), file.get())) return defaultMusicRoot;
    std::string root(buffer);
    if (!root.empty() && root.back() == '\n') root.pop_back();
    if (!root.empty() && root.back() == '\r') root.pop_back();
    return validMusicRoot(root) ? root : defaultMusicRoot;
}

bool saveMusicRoot(const std::string& appRoot, const std::string& root) {
    if (!validMusicRoot(root)) return false;
    makeDirectory(appRoot);
    makeDirectory(appRoot + "/config");
    return writeSafely(appRoot + "/config/music-root.txt", [&](std::FILE* file) {
        return std::fputs(root.c_str(), file) >= 0 && std::fputc('\n', file) != EOF;
    });
}

MusicLibrary scanMusic(const std::string& root, const std::string& appRoot,
                       const std::function<bool()>& cancelled,
                       const std::function<void(ScanProgress)>& progress) {
    MusicLibrary library;
    library.root = root;
    while (library.root.size() > 1 && library.root.back() == '/' &&
           library.root[library.root.size() - 2] != ':') library.root.pop_back();
    if (library.root.empty()) return library;
    const auto cache = appRoot + "/cache/library-v1.bin";
    Index index;
    bool validCache = readIndex(cache, index);
    if (!validCache) {
        index.clear();
        validCache = readIndex(cache + ".bak", index);
        if (!validCache) index.clear();
    }
    const auto report = [&](bool saving) {
        if (progress) progress({static_cast<unsigned>(library.tracks.size()),
                                static_cast<unsigned>(library.folders.size()), saving});
    };
    walk(library, index, library.root, 0, cancelled, [&] { report(false); });
    if (!library.available || (cancelled && cancelled())) return library;
    report(true);
    std::sort(library.folders.begin(), library.folders.end());
    std::sort(library.tracks.begin(), library.tracks.end(), [](const Track& a, const Track& b) {
        const auto order = compareTitles(a.title, b.title);
        return order == 0 ? a.path < b.path : order < 0;
    });
    if (validCache && library.reused == library.tracks.size() && index.size() == library.tracks.size()) {
        library.cacheSaved = hasLibraryCatalogue(library.root, appRoot) ||
                            saveLibraryCatalogue(library, appRoot);
        return library;
    }
    makeDirectory(appRoot);
    makeDirectory(appRoot + "/cache");
    const bool catalogueSaved = saveLibraryCatalogue(library, appRoot);
    library.cacheSaved = catalogueSaved && writeSafely(cache, [&](std::FILE* file) {
        auto version = cacheVersion;
        auto count = static_cast<std::uint32_t>(library.tracks.size());
        if (!value(file, version, true) || !value(file, count, true)) return false;
        for (auto& track : library.tracks) {
            if (!record(file, track, true)) return false;
        }
        return true;
    });
    return library;
}

} // namespace poket::music
