#pragma once

#include <string>

namespace poket::music {

class Graphics {
public:
    Graphics();
    ~Graphics();
    Graphics(const Graphics&) = delete;
    Graphics& operator=(const Graphics&) = delete;
};

bool keyboard(std::string& text, const char* hint);

} // namespace poket::music
