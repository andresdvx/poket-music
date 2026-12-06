#pragma once

#include <3ds.h>

namespace poket::music {

class PowerManager {
public:
    explicit PowerManager(bool enabled);
    ~PowerManager();
    PowerManager(const PowerManager&) = delete;
    PowerManager& operator=(const PowerManager&) = delete;

    bool displayEnabled() const { return !dark_; }
    bool lidSeen() const { return lidSeen_; }
    bool sleepBlocked() const { return held_ && !aptIsSleepAllowed(); }
    unsigned sleepEvents() const { return sleepEvents_; }
    void update(bool enabled, bool idle, bool playing, bool preparingTrack);
    void release();

private:
    bool restoreBacklights();
    void hold();
    static void onAptEvent(APT_HookType event, void* context);

    aptHookCookie hook_{};
    bool ptmu_ = false;
    bool lcd_ = false;
    bool failed_ = false;
    bool held_ = false;
    bool startup_ = true;
    bool priorSleepAllowed_ = true;
    bool dark_ = false;
    bool lidSeen_ = false;
    unsigned sleepEvents_ = 0;
    u64 nextPoll_ = 0;
};

} // namespace poket::music
