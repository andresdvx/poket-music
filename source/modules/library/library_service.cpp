#include "poket/library_service.hpp"

#include <limits>

namespace poket::music {
namespace {

class Guard {
public:
    explicit Guard(LightLock& lock) : lock_(lock) { LightLock_Lock(&lock_); }
    ~Guard() { LightLock_Unlock(&lock_); }
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
private:
    LightLock& lock_;
};

} // namespace

LibraryService::LibraryService() {
    LightLock_Init(&lock_);
    LightEvent_Init(&wake_, RESET_ONESHOT);
    worker_ = threadCreate([](void* data) { static_cast<LibraryService*>(data)->run(); },
                           this, 64 * 1024, 0x32, -2, false);
    if (!worker_) status_.scanning = false;
}

LibraryService::~LibraryService() {
    if (worker_) {
        exit_ = true;
        LightEvent_Signal(&wake_);
        threadJoin(worker_, std::numeric_limits<u64>::max());
        threadFree(worker_);
    }
}

void LibraryService::scan(std::string root) {
    if (!worker_) return;
    {
        const Guard guard(lock_);
        if (!root.empty()) requestedRoot_ = std::move(root);
        status_.scanning = true;
        status_.progress = {};
        ++scanRevision_;
    }
    LightEvent_Signal(&wake_);
}

void LibraryService::cover(std::shared_ptr<const Track> track) {
    if (!worker_) return;
    {
        const Guard guard(lock_);
        requestedCover_ = std::move(track);
    }
    LightEvent_Signal(&wake_);
}

LibraryStatus LibraryService::status() const {
    const Guard guard(lock_);
    return status_;
}

CoverResult LibraryService::artwork() const {
    const Guard guard(lock_);
    return cover_;
}

void LibraryService::run() {
    std::string root = loadMusicRoot(appDataRoot);
    bool saved = true;
    unsigned completed = 0;
    std::shared_ptr<const Track> lastCover;
    while (!exit_) {
        std::shared_ptr<const Track> track;
        std::string newRoot;
        unsigned revision;
        {
            const Guard guard(lock_);
            revision = scanRevision_;
            newRoot = std::move(requestedRoot_);
            requestedRoot_.clear();
            track = requestedCover_;
        }
        if (!newRoot.empty()) {
            root = std::move(newRoot);
            saved = saveMusicRoot(appDataRoot, root);
        }
        if (track != lastCover) {
            std::shared_ptr<const CoverPixels> decoded;
            if (track) {
                auto pixels = std::make_shared<CoverPixels>();
                if (loadCover(*track, appDataRoot, *pixels)) decoded = std::move(pixels);
            }
            {
                const Guard guard(lock_);
                if (requestedCover_ == track) cover_ = {track, std::move(decoded)};
            }
            lastCover = std::move(track);
            continue;
        }
        if (revision != completed) {
            u64 nextReport = 0;
            auto library = std::make_shared<MusicLibrary>(scanMusic(root, appDataRoot, [&] {
                return exit_.load() || scanRevision_.load() != revision;
            }, [&](ScanProgress progress) {
                const auto now = svcGetSystemTick();
                if (!progress.saving && now < nextReport) return;
                nextReport = now + SYSCLOCK_ARM11 / 8;
                const Guard guard(lock_);
                if (scanRevision_ == revision) status_.progress = progress;
            }));
            completed = revision;
            {
                const Guard guard(lock_);
                if (scanRevision_ == revision) status_ = {std::move(library), false, saved, {}};
            }
            continue;
        }
        LightEvent_Wait(&wake_);
    }
}

} // namespace poket::music
