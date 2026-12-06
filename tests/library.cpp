#include "poket/library_view.hpp"
#include "core/filesystem/file_stamp.hpp"

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace fs = std::filesystem;
using namespace poket::music;

namespace {

using Bytes = std::vector<unsigned char>;
const Bytes redPng{
    0x89, 0x50, 0x4e, 0x47, 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R',
    0, 0, 0, 1, 0, 0, 0, 1, 8, 2, 0, 0, 0, 0x90, 0x77, 0x53, 0xde,
    0, 0, 0, 12, 'I', 'D', 'A', 'T', 0x78, 0x9c, 0x63, 0xf8, 0xcf, 0xc0, 0, 0,
    3, 1, 1, 0, 0xc9, 0xfe, 0x92, 0xef, 0, 0, 0, 0, 'I', 'E', 'N', 'D',
    0xae, 0x42, 0x60, 0x82
};

void append(Bytes& dest, std::string_view text) { dest.insert(dest.end(), text.begin(), text.end()); }
void append(Bytes& dest, const Bytes& bytes) { dest.insert(dest.end(), bytes.begin(), bytes.end()); }

void little(Bytes& out, unsigned value, unsigned size) {
    for (unsigned i = 0; i < size; ++i) out.push_back(static_cast<unsigned char>(value >> (8 * i)));
}

void syncsafe(Bytes& out, unsigned size) {
    for (int shift = 21; shift >= 0; shift -= 7) out.push_back((size >> shift) & 0x7f);
}

void frame(Bytes& out, std::string_view key, const Bytes& bytes) {
    append(out, key);
    syncsafe(out, bytes.size());
    out.insert(out.end(), {0, 0});
    append(out, bytes);
}

void riffChunk(Bytes& out, std::string_view key, const Bytes& bytes) {
    append(out, key);
    little(out, bytes.size(), 4);
    append(out, bytes);
    if (bytes.size() % 2) out.push_back(0);
}

void write(const fs::path& path, const Bytes& bytes) {
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    assert(file);
}

void makeWav(const fs::path& path) {
    Bytes wav, body{'W', 'A', 'V', 'E'}, format, info{'I', 'N', 'F', 'O'};
    little(format, 1, 2);
    little(format, 1, 2);
    little(format, 8000, 4);
    little(format, 8000, 4);
    little(format, 1, 2);
    little(format, 8, 2);
    riffChunk(body, "fmt ", format);
    riffChunk(body, "data", Bytes(8000, 128));
    riffChunk(info, "INAM", {'P', 'C', 'M', 0});
    riffChunk(info, "IART", {'A', 'd', 'a', 0});
    riffChunk(body, "LIST", info);
    riffChunk(wav, "RIFF", body);
    write(path, wav);
}

void makeMp3(const fs::path& path, const char* original) {
    Bytes tag, title{3}, artist{0, 0xc1, 'l', 'v', 'a', 'r', 'o'};
    Bytes album{1, 0xff, 0xfe, 'N', 0, 'o', 0, 'c', 0, 'h', 0, 'e', 0};
    Bytes picture{0};
    append(title, "Signal");
    frame(tag, "TIT2", title);
    frame(tag, "TPE1", artist);
    frame(tag, "TALB", album);
    frame(tag, "TCON", {3, 'J', 'a', 'z', 'z'});
    frame(tag, "TRCK", {3, '2', '/', '9'});
    append(picture, "image/png");
    picture.insert(picture.end(), {0, 3, 0});
    append(picture, redPng);
    frame(tag, "APIC", picture);
    Bytes mp3{'I', 'D', '3', 4, 0, 0};
    syncsafe(mp3, tag.size());
    append(mp3, tag);
    std::ifstream stream(original, std::ios::binary);
    assert(stream);
    mp3.insert(mp3.end(), std::istreambuf_iterator<char>(stream), {});
    write(path, mp3);
}

} // namespace

int main(int argc, char** argv) {
    assert(argc == 4 || argc == 5);
    const fs::path sandbox(argv[1]);
    assert(!sandbox.empty() && fs::is_directory(sandbox));
    const auto root = sandbox / "Music";
    const auto album = root / "Album";
    const auto app = (sandbox / "app").string();
    assert(!fs::exists(root) && !fs::exists(app));
    fs::create_directories(album);
    makeWav(root / "tone.WAV");
    makeMp3(album / "track.MP3", argv[2]);
    fs::copy_file(argv[3], album / "vorbis.ogg");
    write(root / "ignored.txt", {});

    ScanProgress progress;
    auto library = std::make_shared<MusicLibrary>(scanMusic(root.string(), app, {}, [&](ScanProgress next) {
        assert(!progress.saving && next.folders >= progress.folders && next.tracks >= progress.tracks);
        progress = next;
    }));
    assert(library->available && library->cacheSaved && library->reused == 0);
    assert(library->tracks.size() == 3 && library->folders.size() == 2);
    assert(progress.saving && progress.tracks == 3 && progress.folders == 2);
    bool cancel = false;
    const auto partial = scanMusic(root.string(), app, [&] { return cancel; }, [&](ScanProgress next) {
        assert(!next.saving);
        cancel = next.tracks == 1;
    });
    assert(cancel && partial.tracks.size() == 1 && !partial.cacheSaved);
    const auto mp3 = std::find_if(library->tracks.begin(), library->tracks.end(),
                                  [](const Track& t) { return t.title == "Signal"; });
    assert(mp3 != library->tracks.end() && mp3->artist == "Álvaro" && mp3->album == "Noche");
    assert(mp3->genre == "Jazz" && mp3->number == 2 && mp3->duration > 0);
    const auto wav = std::find_if(library->tracks.begin(), library->tracks.end(),
                                  [](const Track& t) { return t.title == "PCM"; });
    assert(wav != library->tracks.end() && wav->artist == "Ada" && wav->duration == 1);
    const auto ogg = std::find_if(library->tracks.begin(), library->tracks.end(),
                                  [](const Track& t) { return fileName(t.path) == "vorbis.ogg"; });
    assert(ogg != library->tracks.end() && ogg->duration > 0);

    CoverPixels pixels{};
    if (argc == 5) {
        assert(ogg->title == "Vorbis tag" && ogg->artist == "Ada" && ogg->album == "Suite");
        assert(ogg->genre == "Ambient" && ogg->number == 4);
        assert(loadCover(*ogg, app, pixels) && pixels.front() == 0xf800);
    }
    assert(loadCover(*mp3, app, pixels) && pixels.front() == 0xf800 && pixels.back() == 0xf800);
    assert(!loadCover(*wav, app, pixels));
    write(root / "tone.png", redPng);
    assert(loadCover(*wav, app, pixels) && pixels[100] == 0xf800);
    pixels.fill(0);
    assert(loadCover(*wav, app, pixels) && pixels[100] == 0xf800);
    assert(scanMusic(root.string(), app).reused == 3);
    assert(saveMusicRoot(app, "sdmc:/Other Music"));
    assert(loadMusicRoot(app) == "sdmc:/Other Music");
    assert(!saveMusicRoot(app, "sdmc:/../Other"));

    LibraryView view;
    view.update(library);
    view.open(LibraryTab::Folders);
    assert(view.rows().size() == 2 && view.rows().front().label == "Album");
    assert(!view.activate() && view.rows().size() == 2 && view.back());
    view.search("ÁLVARO");
    assert(view.rows().size() == 1 && view.activate()->title == "Signal");
    view.open(LibraryTab::Albums);
    assert(view.rows().size() >= 2 && view.selectVisible(1));
    assert(!view.activate() && view.rows().front().track->number == 2 && view.back());

    struct stat info{};
    assert(stat(wav->path.c_str(), &info) == 0);
    info.st_mtime = 0; // Exercise the fingerprint fallback used by libctru.
    std::uint64_t oldStamp = 0, newStamp = 0;
    assert(fileStamp(wav->path, info, oldStamp));
    {
        std::fstream update(wav->path, std::ios::binary | std::ios::in | std::ios::out);
        update.seekp(100);
        update.put('\x7f');
    }
    assert(fileStamp(wav->path, info, newStamp) && oldStamp != newStamp);
    fs::remove(album / "vorbis.ogg");
    const auto changed = scanMusic(root.string(), app);
    assert(changed.tracks.size() == 2 && changed.reused >= 1);
    write(fs::path(app) / "cache/library-v1.bin", {1, 2, 3});
    assert(scanMusic(root.string(), app).reused == 0);
}
