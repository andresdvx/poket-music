#pragma once

#include "poket/playback.hpp"

namespace poket::music {

enum class SavePart : unsigned { Settings = 1, Playlists = 2, History = 4, All = 7 };
PlayerData loadPlayerData(const std::string& appRoot);
bool savePlayerData(const std::string& appRoot, const PlayerData& data, unsigned parts);

} // namespace poket::music
