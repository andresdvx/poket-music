#include "cover_texture.hpp"

namespace poket::music {

CoverTexture::~CoverTexture() {
    if (ready_) C3D_TexDelete(&texture_);
}

C2D_Image CoverTexture::update(const std::shared_ptr<const CoverPixels>& pixels) {
    if (!pixels) return {};
    if (pixels != uploaded_) {
        if (!ready_) {
            ready_ = C3D_TexInit(&texture_, coverSide, coverSide, GPU_RGB565);
            if (!ready_) return {};
            C3D_TexSetFilter(&texture_, GPU_LINEAR, GPU_LINEAR);
        }
        // PICA200 stores each 8x8 tile in Morton order.
        auto* tiled = static_cast<std::uint16_t*>(texture_.data);
        for (unsigned y = 0; y < coverSide; ++y) {
            for (unsigned x = 0; x < coverSide; ++x) {
                const unsigned within = (x & 1) | ((y & 1) << 1) | ((x & 2) << 1) |
                    ((y & 2) << 2) | ((x & 4) << 2) | ((y & 4) << 3);
                tiled[((y / 8) * (coverSide / 8) + x / 8) * 64 + within] = (*pixels)[y * coverSide + x];
            }
        }
        C3D_TexFlush(&texture_);
        uploaded_ = pixels;
    }
    static const Tex3DS_SubTexture full{coverSide, coverSide, 0, 1, 1, 0};
    return {&texture_, &full};
}

} // namespace poket::music
