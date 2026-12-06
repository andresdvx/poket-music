#pragma once

#include <cstdio>
#include <memory>

namespace poket::music {

struct FileCloser {
    void operator()(std::FILE* file) const { std::fclose(file); }
};

using InputFile = std::unique_ptr<std::FILE, FileCloser>;

inline InputFile openInput(const char* path) {
    return InputFile(std::fopen(path, "rb"));
}

} // namespace poket::music
