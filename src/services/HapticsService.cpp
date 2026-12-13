#include "services/HapticsService.hpp"

#include <M5Unified.h>

void HapticsService::pulse(uint32_t nowMs, uint16_t durationMs, uint8_t level)
{
    // TODO(#5) (bring-up step 4):
    //   - do nothing if !mEnabled
    //   - motor on:  M5.Power.setVibration(level);
    //   - mActive = true; mOffAtMs = nowMs + durationMs;
    (void)nowMs;
    (void)durationMs;
    (void)level;
}

void HapticsService::update(uint32_t nowMs)
{
    // TODO(#5): if mActive and the time has elapsed → M5.Power.setVibration(0); mActive = false;
    // Tip: write the time comparison overflow-safe: (int32_t)(nowMs - mOffAtMs) >= 0
    (void)nowMs;
}
