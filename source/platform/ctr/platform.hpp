#pragma once

#include <string>

namespace poket::music {

class HomeButtonBlock {
public:
    HomeButtonBlock();
    ~HomeButtonBlock();
    HomeButtonBlock(const HomeButtonBlock&) = delete;
    HomeButtonBlock& operator=(const HomeButtonBlock&) = delete;

private:
    bool wasAllowed_;
};

class Graphics {
public:
    Graphics();
    ~Graphics();
    Graphics(const Graphics&) = delete;
    Graphics& operator=(const Graphics&) = delete;
};

bool keyboard(std::string& text, const char* hint);

} // namespace poket::music
