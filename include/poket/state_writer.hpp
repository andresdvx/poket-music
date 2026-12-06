#pragma once

#include <3ds.h>
#include <atomic>
#include "poket/player_storage.hpp"

namespace poket::music {

class StateWriter {
public:
    StateWriter();
    ~StateWriter();
    StateWriter(const StateWriter&) = delete;
    StateWriter& operator=(const StateWriter&) = delete;

    void submit(const PlayerData& data, SavePart part);
    void flush();
    bool failed() const { return failures_.load() != 0; }

private:
    void run();
    LightLock lock_{};
    LightEvent wake_{};
    PlayerData pending_;
    Thread worker_ = nullptr;
    unsigned parts_ = 0;
    bool closing_ = false;
    std::atomic<unsigned> failures_{0};
};

} // namespace poket::music
