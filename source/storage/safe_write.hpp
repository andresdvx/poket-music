#pragma once

#include <cstdio>
#include <cstdint>
#include <functional>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace poket::music {

inline void makeDirectory(const std::string& path) {
    mkdir(path.c_str(), 0777);
}

inline bool writeSafely(const std::string& path, const std::function<bool(std::FILE*)>& write) {
    const auto temporary = path + ".tmp";
    auto* file = std::fopen(temporary.c_str(), "wb");
    if (!file) return false;
    const bool written = write(file) && std::fflush(file) == 0 && fsync(fileno(file)) == 0;
    const bool closed = std::fclose(file) == 0;
    if (written && closed) {
        const auto backup = path + ".bak";
        struct stat existing{};
        const bool hasOriginal = stat(path.c_str(), &existing) == 0;
        const bool moved = hasOriginal && std::rename(path.c_str(), backup.c_str()) == 0;
        if ((!hasOriginal || moved) && std::rename(temporary.c_str(), path.c_str()) == 0) {
            std::remove(backup.c_str());
            return true;
        }
        if (moved) std::rename(backup.c_str(), path.c_str());
    }
    std::remove(temporary.c_str());
    return false;
}

} // namespace poket::music
