#pragma once
// Vibration motor, non-blocking.
// pulse() starts a pulse, update() switches it off once it has elapsed –
// so a pulse never blocks the main loop (no delay()!).

#include <cstdint>

class HapticsService
{
public:
    void setEnabled(bool on) { mEnabled = on; }
    bool enabled() const { return mEnabled; }

    // Starts a pulse of length durationMs with strength level (0..255).
    void pulse(uint32_t nowMs, uint16_t durationMs = 60, uint8_t level = 200);

    // Call regularly; switches the motor off once the pulse has elapsed.
    void update(uint32_t nowMs);

private:
    bool mEnabled = true;
    bool mActive = false;
    uint32_t mOffAtMs = 0;
};
