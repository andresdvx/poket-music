#pragma once

#include <citro2d.h>
#include <memory>
#include "poket/library.hpp"

namespace poket::music {

class CoverTexture {
public:
    CoverTexture() = default;
    ~CoverTexture();
    CoverTexture(const CoverTexture&) = delete;
    CoverTexture& operator=(const CoverTexture&) = delete;
    C2D_Image update(const std::shared_ptr<const CoverPixels>& pixels);

private:
    C3D_Tex texture_{};
    bool ready_ = false;
    std::shared_ptr<const CoverPixels> uploaded_;
};

} // namespace poket::music
