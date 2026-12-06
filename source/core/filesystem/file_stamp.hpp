#pragma once

#include <cstdio>
#include <cstdint>
#include <string>
#include <sys/stat.h>

namespace poket::music {

inline bool fileStamp(const std::string& path, const struct stat& info, std::uint64_t& stamp) {
    if (info.st_mtime != 0) {
        stamp = static_cast<std::uint64_t>(info.st_mtime);
        return true;
    }
    // libctru's archive stat reports a size but no modification timestamp.
    auto* file = std::fopen(path.c_str(), "rb");
    if (!file) return false;
    unsigned char bytes[4096];
    const auto size = static_cast<std::uint64_t>(info.st_size);
    const auto tail = size > sizeof(bytes) ? size - sizeof(bytes) : 0;
    const std::uint64_t offsets[]{0, tail / 2, tail};
    stamp = 14695981039346656037ULL;
    bool ok = true;
    for (unsigned i = 0; i < 3; ++i) {
        if (i && offsets[i] == offsets[i - 1]) continue;
        if (fseeko(file, static_cast<off_t>(offsets[i]), SEEK_SET)) {
            ok = false;
            break;
        }
        const auto count = std::fread(bytes, 1, sizeof(bytes), file);
        if (std::ferror(file)) {
            ok = false;
            break;
        }
        for (std::size_t j = 0; j < count; ++j) stamp = (stamp ^ bytes[j]) * 1099511628211ULL;
    }
    std::fclose(file);
    return ok;
}

} // namespace poket::music
