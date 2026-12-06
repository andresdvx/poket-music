#include "poket/player_storage.hpp"
#include "poket/library.hpp"
#include "core/filesystem/file_handle.hpp"
#include "safe_write.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>

#define PICOJSON_ASSERT(e) assert(e)
#include <picojson.h>

namespace poket::music {
namespace {

using Json = picojson::value;
using Object = picojson::object;
using Array = picojson::array;

bool boundedJson(std::string_view text) {
    unsigned depth = 0, tokens = 0;
    bool quoted = false, escaped = false;
    for (const char ch : text) {
        if (quoted) {
            if (escaped) escaped = false;
            else if (ch == '\\') escaped = true;
            else if (ch == '"') quoted = false;
        } else if (ch == '"') {
            quoted = true;
        } else if (ch == '[' || ch == '{') {
            if (++depth > 6 || ++tokens > 12000) return false;
        } else if (ch == ']' || ch == '}') {
            if (!depth) return false;
            --depth;
        } else if (ch == ',' || ch == ':') {
            if (++tokens > 12000) return false;
        }
    }
    return !quoted && !depth;
}

Json readFrom(const std::string& path, long limit) {
    const auto file = openInput(path.c_str());
    if (!file || std::fseek(file.get(), 0, SEEK_END)) return {};
    const auto size = std::ftell(file.get());
    if (size <= 0 || size > limit || std::fseek(file.get(), 0, SEEK_SET)) return {};
    std::string text(size, '\0');
    if (std::fread(text.data(), 1, text.size(), file.get()) != text.size() || !boundedJson(text)) return {};
    std::string error;
    Json value;
    try {
        auto end = picojson::parse(value, text.cbegin(), text.cend(), &error);
        if (!error.empty() || !value.is<Object>()) return {};
        for (; end != text.cend(); ++end) {
            if (*end != ' ' && *end != '\t' && *end != '\r' && *end != '\n') return {};
        }
    } catch (const std::exception&) {
        return {};
    }
    const auto& version = value.get("version");
    return version.is<double>() && version.get<double>() == 1 ? value : Json{};
}

Json read(const std::string& path, long limit) {
    auto value = readFrom(path, limit);
    return value.is<Object>() ? value : readFrom(path + ".bak", limit);
}

std::string str(const Json& value, const char* key, unsigned limit) {
    const auto& field = value.get(key);
    if (!field.is<std::string>() || field.get<std::string>().size() > limit) return {};
    return field.get<std::string>();
}

unsigned number(const Json& value, const char* key, unsigned fallback, unsigned maximum) {
    const auto& field = value.get(key);
    if (!field.is<double>()) return fallback;
    const auto amount = field.get<double>();
    return std::isfinite(amount) && amount >= 0 && amount <= maximum && amount == std::floor(amount)
        ? static_cast<unsigned>(amount) : fallback;
}

bool flag(const Json& value, const char* key) {
    const auto& field = value.get(key);
    return field.is<bool>() && field.get<bool>();
}

bool write(const std::string& path, Object object) {
    object.emplace("version", Json(1.0));
    const auto text = Json(std::move(object)).serialize();
    return writeSafely(path, [&](std::FILE* file) {
        return std::fwrite(text.data(), 1, text.size(), file) == text.size() && std::fputc('\n', file) != EOF;
    });
}

} // namespace

PlayerData loadPlayerData(const std::string& appRoot) {
    PlayerData data;
    const auto settings = read(appRoot + "/config/settings.json", 8192);
    if (settings.is<Object>()) {
        data.settings.volume = number(settings, "volume", 100, 100);
        data.settings.lightTheme = flag(settings, "lightTheme");
        data.settings.shuffle = flag(settings, "shuffle");
        const auto& lid = settings.get("playWithLidClosed");
        if (lid.is<bool>()) data.settings.playWithLidClosed = lid.get<bool>();
        data.settings.repeat = static_cast<RepeatMode>(number(settings, "repeat", 0, 2));
        data.settings.accent = static_cast<AccentColor>(
            number(settings, "accent", static_cast<unsigned>(data.settings.accent),
                   static_cast<unsigned>(AccentColor::Peach)));
        data.settings.display = static_cast<PlayerDisplay>(
            number(settings, "display", 0, static_cast<unsigned>(PlayerDisplay::Compact)));
        auto path = str(settings, "lastPath", 1000);
        if (validTrackReference(path)) {
            data.settings.lastPath = std::move(path);
            data.settings.lastPosition = number(settings, "lastPosition", 0, UINT32_MAX);
        }
    }

    const auto playlists = read(appRoot + "/data/playlists.json", 8 * 1024 * 1024);
    if (playlists.is<Object>() && playlists.get("playlists").is<Array>()) {
        unsigned references = 0;
        for (const auto& item : playlists.get("playlists").get<Array>()) {
            if (data.playlists.size() == maxPlaylists) break;
            if (!item.is<Object>() || !item.get("tracks").is<Array>() ||
                !renamePlaylist(data.playlists, std::nullopt, str(item, "name", 96))) continue;
            auto& tracks = data.playlists.back().tracks;
            for (const auto& track : item.get("tracks").get<Array>()) {
                if (tracks.size() == maxPlaylistTracks || references == maxPlaylistReferences) break;
                if (track.is<std::string>() && validTrackReference(track.get<std::string>())) {
                    tracks.push_back(track.get<std::string>());
                    ++references;
                }
            }
        }
    }

    const auto history = read(appRoot + "/data/history.json", 512 * 1024);
    if (history.is<Object>() && history.get("history").is<Array>()) {
        for (const auto& item : history.get("history").get<Array>()) {
            if (data.history.size() == maxHistory) break;
            if (!item.is<Object>()) continue;
            auto path = str(item, "path", 1000);
            if (!validTrackReference(path)) continue;
            const auto& date = item.get("playedAt");
            std::uint64_t timestamp = 0;
            if (date.is<double>() && date.get<double>() > 0 && date.get<double>() <= 253402300799.0) {
                timestamp = static_cast<std::uint64_t>(date.get<double>());
            }
            data.history.push_back({std::move(path), str(item, "title", 300), timestamp});
        }
    }
    return data;
}

bool savePlayerData(const std::string& appRoot, const PlayerData& data, unsigned parts) {
    makeDirectory(appRoot);
    makeDirectory(appRoot + "/config");
    makeDirectory(appRoot + "/data");
    bool saved = true;
    if (parts & static_cast<unsigned>(SavePart::Settings)) {
        const auto& cfg = data.settings;
        saved &= write(appRoot + "/config/settings.json", {
            {"volume", Json(double(cfg.volume))}, {"lightTheme", Json(cfg.lightTheme)},
            {"shuffle", Json(cfg.shuffle)}, {"repeat", Json(double(cfg.repeat))},
            {"lastPath", Json(cfg.lastPath)}, {"lastPosition", Json(double(cfg.lastPosition))},
            {"accent", Json(double(cfg.accent))}, {"display", Json(double(cfg.display))},
            {"playWithLidClosed", Json(cfg.playWithLidClosed)}
        });
    }
    if (parts & static_cast<unsigned>(SavePart::Playlists)) {
        Array lists;
        for (const auto& list : data.playlists) {
            Array tracks;
            for (const auto& track : list.tracks) tracks.emplace_back(track);
            lists.emplace_back(Object{{"name", Json(list.name)}, {"tracks", Json(std::move(tracks))}});
        }
        saved &= write(appRoot + "/data/playlists.json", {{"playlists", Json(std::move(lists))}});
    }
    if (parts & static_cast<unsigned>(SavePart::History)) {
        Array entries;
        for (const auto& entry : data.history) {
            entries.emplace_back(Object{{"path", Json(entry.path)}, {"title", Json(entry.title)},
                                        {"playedAt", Json(double(entry.playedAt))}});
        }
        saved &= write(appRoot + "/data/history.json", {{"history", Json(std::move(entries))}});
    }
    return saved;
}

bool saveLibraryCatalogue(const MusicLibrary& library, const std::string& appRoot) {
    makeDirectory(appRoot);
    makeDirectory(appRoot + "/data");
    return writeSafely(appRoot + "/data/library.json", [&](std::FILE* file) {
        const auto root = Json(library.root).serialize();
        if (std::fprintf(file, "{\"version\":1,\"root\":%s,\"tracks\":[", root.c_str()) < 0) return false;
        bool first = true;
        for (const auto& track : library.tracks) {
            const auto text = Json(Object{
                {"path", Json(track.path)}, {"title", Json(track.title)}, {"artist", Json(track.artist)},
                {"album", Json(track.album)}, {"genre", Json(track.genre)},
                {"duration", Json(double(track.duration))}, {"track", Json(double(track.number))}
            }).serialize();
            if ((!first && std::fputc(',', file) == EOF) ||
                std::fwrite(text.data(), 1, text.size(), file) != text.size()) return false;
            first = false;
        }
        return std::fputs("]}\n", file) >= 0;
    });
}

bool hasLibraryCatalogue(const std::string& root, const std::string& appRoot) {
    const auto file = openInput((appRoot + "/data/library.json").c_str());
    if (!file) return false;
    const auto start = "{\"version\":1,\"root\":" + Json(root).serialize() + ",\"tracks\":[";
    std::string actual(start.size(), '\0');
    return std::fread(actual.data(), 1, actual.size(), file.get()) == actual.size() && actual == start;
}

} // namespace poket::music
