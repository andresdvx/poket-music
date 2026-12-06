#include "poket/library.hpp"
#include "poket/player_storage.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <set>

namespace fs = std::filesystem;
using namespace poket::music;

namespace {

constexpr char first[] = "sdmc:/Music/a.mp3";
constexpr char second[] = "sdmc:/Music/b.ogg";
constexpr char third[] = "sdmc:/Music/c.wav";

void queueTest() {
    PlaybackQueue queue(123);
    assert(!queue.next(Advance::Completed) && !queue.previous());
    queue.replace({first, second, third}, 1);
    assert(*queue.current() == second && queue.previous() && *queue.current() == first);
    assert(queue.next(Advance::Completed) && *queue.current() == second);
    queue.setRepeat(RepeatMode::One);
    assert(queue.next(Advance::Completed) && *queue.current() == second);
    assert(queue.next(Advance::Manual) && *queue.current() == third);
    assert(!queue.next(Advance::InvalidFile));
    queue.setRepeat(RepeatMode::All);
    assert(queue.next(Advance::Completed) && *queue.current() == first);
    assert(queue.previous() && *queue.current() == third);
    queue.setShuffle(true);
    assert(queue.shuffle() && *queue.current() == third);
    queue.setRepeat(RepeatMode::Off);
    std::set<std::string> seen;
    do { assert(seen.insert(*queue.current()).second); } while (queue.next(Advance::Completed));
    assert(seen.size() == 3 && !queue.select(3));
    assert(queue.append("sdmc:/Music/d.mp3") && queue.next(Advance::Manual));
    assert(*queue.current() == "sdmc:/Music/d.mp3");
    assert(!queue.append("sdmc:/../outside.mp3") && !queue.append("sdmc:/Music/a.png"));
    queue.setShuffle(false);
    assert(queue.cursor() == 3 && *queue.path(1) == second);

    constexpr char fourth[] = "sdmc:/Music/d.mp3";
    queue.replace({}, 0);
    assert(!queue.moveUpcoming(0, true) && !queue.playNext("sdmc:/Music/a.png"));
    assert(queue.playNext(first) && *queue.current() == first);
    queue.replace({first, second, third}, 0);
    assert(queue.playNext(third) && queue.size() == 3 && *queue.path(1) == third);
    assert(queue.playNext(fourth) && *queue.path(1) == fourth && *queue.path(2) == third);
    assert(!queue.moveUpcoming(0, true) && !queue.moveUpcoming(1, false) && !queue.moveUpcoming(3, true));
    assert(queue.moveUpcoming(2, false) && *queue.current() == first && *queue.path(1) == third);
    queue.setShuffle(true);
    queue.setShuffle(false);
    assert(*queue.path(1) == third && *queue.path(2) == fourth);
    queue.setShuffle(true);
    assert(queue.playNext(fourth) && queue.next(Advance::Completed) && *queue.current() == fourth);
    assert(!queue.moveUpcoming(queue.cursor(), true) && !queue.moveUpcoming(queue.cursor() + 1, false));
    queue.replace(std::vector<std::string>(maxQueueTracks, third), 0);
    assert(!queue.playNext(first) && queue.playNext(third) && queue.size() == maxQueueTracks);
}

} // namespace

int main(int argc, char** argv) {
    assert(argc == 2 && argv[1][0] && fs::is_directory(argv[1]));
    const auto app = fs::path(argv[1]) / "app";
    assert(!fs::exists(app));
    queueTest();

    PlayerData data;
    data.settings = {40, true, true, RepeatMode::All, second, 73};
    data.settings.accent = AccentColor::Amber;
    data.settings.display = PlayerDisplay::Spectrum;
    data.settings.playWithLidClosed = false;
    assert(renamePlaylist(data.playlists, std::nullopt, "  Mix á  "));
    assert(!renamePlaylist(data.playlists, std::nullopt, "MIX Á"));
    assert(renamePlaylist(data.playlists, 0, "Night \"mix\""));
    assert(appendToPlaylist(data.playlists, 0, first) && appendToPlaylist(data.playlists, 0, second));
    assert(movePlaylistTrack(data.playlists[0], 1, false));
    assert(data.playlists[0].tracks.front() == second);
    assert(removePlaylistTrack(data.playlists[0], 1) && !removePlaylistTrack(data.playlists[0], 1));
    for (unsigned i = 0; i <= maxHistory; ++i) recordHistory(data.history, {second, "Title", i});
    assert(data.history.size() == maxHistory && data.history.front().playedAt == maxHistory);
    assert(savePlayerData(app.string(), data, static_cast<unsigned>(SavePart::All)));

    auto loaded = loadPlayerData(app.string());
    assert(loaded.settings.volume == 40 && loaded.settings.lightTheme && loaded.settings.shuffle);
    assert(loaded.settings.repeat == RepeatMode::All && loaded.settings.lastPath == second &&
           loaded.settings.lastPosition == 73);
    assert(loaded.settings.accent == AccentColor::Amber && loaded.settings.display == PlayerDisplay::Spectrum);
    assert(!loaded.settings.playWithLidClosed);
    assert(loaded.playlists.size() == 1 && loaded.playlists[0].name == "Night \"mix\"");
    assert(loaded.playlists[0].tracks == std::vector<std::string>{second});
    assert(loaded.history.size() == maxHistory && loaded.history.front().playedAt == maxHistory);

    const auto settings = app / "config/settings.json";
    fs::rename(settings, settings.string() + ".bak");
    std::ofstream(settings) << "{\"version\":1,\"volume\":1e10000}";
    loaded = loadPlayerData(app.string());
    assert(loaded.settings.volume == 40 && loaded.playlists.size() == 1);

    data.settings.volume = 80;
    assert(savePlayerData(app.string(), data, static_cast<unsigned>(SavePart::Settings)));
    assert(loadPlayerData(app.string()).settings.volume == 80);
    std::ofstream(settings) << "{\"version\":1,\"lightTheme\":true}";
    loaded = loadPlayerData(app.string());
    assert(loaded.settings.lightTheme && loaded.settings.playWithLidClosed && loaded.settings.accent == AccentColor::Peach &&
           loaded.settings.display == PlayerDisplay::Cover);

    MusicLibrary catalogue;
    catalogue.root = "sdmc:/Music";
    Track track;
    track.path = first;
    track.title = "Song";
    catalogue.tracks.push_back(track);
    assert(saveLibraryCatalogue(catalogue, app.string()));
    assert(hasLibraryCatalogue(catalogue.root, app.string()));
    assert(!hasLibraryCatalogue("sdmc:/Other", app.string()));
}
