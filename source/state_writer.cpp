#include "poket/state_writer.hpp"
#include "poket/library.hpp"

#include <limits>

namespace poket::music {

StateWriter::StateWriter() {
    LightLock_Init(&lock_);
    LightEvent_Init(&wake_, RESET_ONESHOT);
    worker_ = threadCreate([](void* data) { static_cast<StateWriter*>(data)->run(); },
                           this, 32 * 1024, 0x32, -2, false);
}

StateWriter::~StateWriter() { flush(); }

void StateWriter::flush() {
    if (!worker_) return;
    LightLock_Lock(&lock_);
    closing_ = true;
    LightLock_Unlock(&lock_);
    LightEvent_Signal(&wake_);
    threadJoin(worker_, std::numeric_limits<u64>::max());
    threadFree(worker_);
    worker_ = nullptr;
}

void StateWriter::submit(const PlayerData& data, SavePart part) {
    const auto mask = static_cast<unsigned>(part) | failures_.load();
    if (!worker_) {
        failures_ = savePlayerData(appDataRoot, data, mask) ? 0 : mask;
        return;
    }
    LightLock_Lock(&lock_);
    if (mask & static_cast<unsigned>(SavePart::Settings)) pending_.settings = data.settings;
    if (mask & static_cast<unsigned>(SavePart::Playlists)) pending_.playlists = data.playlists;
    if (mask & static_cast<unsigned>(SavePart::History)) pending_.history = data.history;
    parts_ |= mask;
    LightLock_Unlock(&lock_);
    LightEvent_Signal(&wake_);
}

void StateWriter::run() {
    for (;;) {
        LightLock_Lock(&lock_);
        const auto parts = parts_;
        const bool closing = closing_;
        auto data = std::move(pending_);
        parts_ = 0;
        LightLock_Unlock(&lock_);
        for (const auto part : {SavePart::Settings, SavePart::Playlists, SavePart::History}) {
            const auto mask = static_cast<unsigned>(part);
            if (!(parts & mask)) continue;
            if (savePlayerData(appDataRoot, data, mask)) failures_.fetch_and(~mask);
            else failures_.fetch_or(mask);
        }
        if (closing) return;
        LightEvent_Wait(&wake_);
    }
}

} // namespace poket::music
