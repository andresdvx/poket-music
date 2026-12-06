#pragma once

#include <3ds.h>
#include <atomic>
#include <memory>
#include "poket/library.hpp"

namespace poket::music {

struct CoverResult {
    std::shared_ptr<const Track> track;
    std::shared_ptr<const CoverPixels> pixels;
};

struct LibraryStatus {
    std::shared_ptr<const MusicLibrary> library;
    bool scanning = true;
    bool rootSaved = true;
    ScanProgress progress;
};

class LibraryService {
public:
    LibraryService();
    ~LibraryService();
    LibraryService(const LibraryService&) = delete;
    LibraryService& operator=(const LibraryService&) = delete;

    void scan(std::string root = {});
    void cover(std::shared_ptr<const Track> track);
    LibraryStatus status() const;
    CoverResult artwork() const;

private:
    void run();

    mutable LightLock lock_{};
    LightEvent wake_{};
    Thread worker_ = nullptr;
    std::atomic<bool> exit_{false};
    std::atomic<unsigned> scanRevision_{1};
    std::string requestedRoot_;
    std::shared_ptr<const Track> requestedCover_;
    LibraryStatus status_;
    CoverResult cover_;
};

} // namespace poket::music
