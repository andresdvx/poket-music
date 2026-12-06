#include "metadata.hpp"
#include "core/filesystem/file_handle.hpp"
#include "core/filesystem/file_stamp.hpp"
#include "storage/safe_write.hpp"

#include <algorithm>
#include <memory>

#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_SIMD
#define STBI_MAX_DIMENSIONS 1024
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace poket::music {
namespace {

using Bytes = std::vector<unsigned char>;
constexpr unsigned slots = 64;

struct Fingerprint {
    std::uint64_t hash = 14695981039346656037ULL;

    void add(std::string_view text) {
        for (unsigned char byte : text) {
            hash = (hash ^ byte) * 1099511628211ULL;
        }
        hash = (hash ^ 255) * 1099511628211ULL;
    }

    void file(const std::string& path) {
        struct stat info{};
        if (!stat(path.c_str(), &info) && S_ISREG(info.st_mode)) {
            std::uint64_t stamp = 0;
            fileStamp(path, info, stamp);
            add(path);
            add(std::to_string(info.st_size));
            add(std::to_string(stamp));
        }
    }
};

Bytes readPicture(const std::string& path) {
    auto file = openInput(path.c_str());
    if (!file || std::fseek(file.get(), 0, SEEK_END)) return {};
    const auto size = std::ftell(file.get());
    if (size <= 0 || size > static_cast<long>(maxPictureBytes) || std::fseek(file.get(), 0, SEEK_SET)) return {};
    Bytes bytes(size);
    if (std::fread(bytes.data(), 1, bytes.size(), file.get()) != bytes.size()) return {};
    return bytes;
}

bool decode(const Bytes& bytes, CoverPixels& pixels) {
    if (bytes.empty()) return false;
    int width = 0, height = 0, channels = 0;
    std::unique_ptr<unsigned char, decltype(&stbi_image_free)> image(
        stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()),
                              &width, &height, &channels, 3), stbi_image_free);
    if (!image || width < 1 || height < 1) return false;
    const int side = std::min(width, height);
    const int left = (width - side) / 2, top = (height - side) / 2;
    for (unsigned y = 0; y < coverSide; ++y) {
        for (unsigned x = 0; x < coverSide; ++x) {
            const auto* p = image.get() +
                ((top + ((2 * y + 1) * side) / (2 * coverSide)) * width +
                  left + ((2 * x + 1) * side) / (2 * coverSide)) * 3;
            pixels[y * coverSide + x] = ((p[0] >> 3) << 11) | ((p[1] >> 2) << 5) | (p[2] >> 3);
        }
    }
    return true;
}

} // namespace

bool loadCover(const Track& track, const std::string& appRoot, CoverPixels& pixels) {
    const auto dot = track.path.find_last_of('.');
    const auto stem = track.path.substr(0, dot);
    const auto parent = parentFolder(track.path);
    const auto folder = parent + (!parent.empty() && parent.back() == '/' ? "" : "/");
    const std::array<std::string, 6> sidecars{
        stem + ".jpg", stem + ".jpeg", stem + ".png",
        folder + "cover.jpg", folder + "cover.jpeg", folder + "cover.png"
    };
    Fingerprint fingerprint;
    fingerprint.add("cover-rgb565-v1");
    fingerprint.add(track.path);
    fingerprint.file(track.path);
    for (const auto& path : sidecars) fingerprint.file(path);
    const auto directory = appRoot + "/cache/covers";
    const auto slot = directory + "/" + std::to_string(fingerprint.hash % slots) + ".bin";
    {
        auto file = openInput(slot.c_str());
        std::uint64_t hash = 0;
        if (file && std::fread(&hash, sizeof(hash), 1, file.get()) == 1 && hash == fingerprint.hash) {
            const int present = std::fgetc(file.get());
            if (present == 0) return false;
            if (present == 1 && std::fread(pixels.data(), sizeof(pixels), 1, file.get()) == 1) return true;
        }
    }
    bool found = decode(embeddedCover(track), pixels);
    for (const auto& path : sidecars) {
        if (found) break;
        found = decode(readPicture(path), pixels);
    }
    makeDirectory(appRoot);
    makeDirectory(appRoot + "/cache");
    makeDirectory(directory);
    writeSafely(slot, [&](std::FILE* file) {
        return std::fwrite(&fingerprint.hash, sizeof(fingerprint.hash), 1, file) == 1 &&
               std::fputc(found ? 1 : 0, file) != EOF &&
               (!found || std::fwrite(pixels.data(), sizeof(pixels), 1, file) == 1);
    });
    return found;
}

} // namespace poket::music
