#pragma once

#include "poket/library.hpp"

namespace poket::music {

inline constexpr unsigned maxPictureBytes = 2 * 1024 * 1024;
std::vector<unsigned char> embeddedCover(const Track& track);

} // namespace poket::music
