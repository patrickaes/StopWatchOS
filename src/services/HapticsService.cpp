#include "services/HapticsService.hpp"

#include <M5Unified.h>

void HapticsService::pulse(uint32_t nowMs, uint16_t durationMs, uint8_t level)
{
    if (mEnabled == true)
    {
        M5.Power.setVibration(level);
        mActive = true;
        mOffAtMs = nowMs + durationMs;
    }
}

void HapticsService::update(uint32_t nowMs)
{
    if (mActive == true)
    {
        if ((int32_t)(nowMs - mOffAtMs) >= 0)
        {
            M5.Power.setVibration(0);
            mActive = false;
        }
    }
}
