#include "power_manager.hpp"
#include "poket/lid_playback.hpp"

namespace poket::music {

PowerManager::PowerManager(bool enabled) {
    // Set the APT policy before initializing graphics or starting audio workers.
    if (enabled && aptIsActive()) hold();
    aptHook(&hook_, onAptEvent, this);
    ptmu_ = R_SUCCEEDED(ptmuInit());
    if (ptmu_) lcd_ = R_SUCCEEDED(gspLcdInit());
}

PowerManager::~PowerManager() {
    release();
    aptUnhook(&hook_);
    if (lcd_) gspLcdExit();
    if (ptmu_) ptmuExit();
}

void PowerManager::onAptEvent(APT_HookType event, void* context) {
    if (event == APTHOOK_ONSLEEP) ++static_cast<PowerManager*>(context)->sleepEvents_;
}

bool PowerManager::restoreBacklights() {
    if (!dark_) return true;
    if (R_FAILED(GSPLCD_PowerOnBacklight(GSPLCD_SCREEN_BOTH))) return false;
    dark_ = false;
    return true;
}

void PowerManager::release() {
    startup_ = false;
    if (!restoreBacklights()) failed_ = true;
    if (held_) {
        aptSetSleepAllowed(priorSleepAllowed_);
        held_ = false;
    }
    nextPoll_ = 0;
}

void PowerManager::hold() {
    if (!held_) {
        priorSleepAllowed_ = aptIsSleepAllowed();
        held_ = true;
    }
    if (aptIsSleepAllowed()) aptSetSleepAllowed(false);
}

void PowerManager::update(bool enabled, bool idle, bool playing, bool preparingTrack) {
    if (!idle) startup_ = false;
    if (!keepPlaybackAwake(enabled, aptIsActive(), playing, preparingTrack, startup_ && idle)) {
        release();
        return;
    }

    hold();
    const auto now = svcGetSystemTick();
    if (now < nextPoll_) return;
    nextPoll_ = now + SYSCLOCK_ARM11 / 12;
    if (!ptmu_ || failed_) {
        if (dark_) restoreBacklights();
        return;
    }
    u8 shell = 0;
    if (R_FAILED(PTMU_GetShellState(&shell)) || shell > 1) {
        failed_ = true;
        restoreBacklights();
        return;
    }
    if (shell == 0) {
        lidSeen_ = true;
        if (lcd_ && !dark_) {
            dark_ = R_SUCCEEDED(GSPLCD_PowerOffBacklight(GSPLCD_SCREEN_BOTH));
            if (!dark_) failed_ = true;
        }
    } else if (shell == 1 && !restoreBacklights()) {
        failed_ = true;
    }
}

} // namespace poket::music
