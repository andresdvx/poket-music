#include "poket/playback.hpp"

namespace poket::music {

void recordHistory(std::vector<HistoryEntry>& history, HistoryEntry entry) {
    history.insert(history.begin(), std::move(entry));
    if (history.size() > maxHistory) history.resize(maxHistory);
}

} // namespace poket::music
