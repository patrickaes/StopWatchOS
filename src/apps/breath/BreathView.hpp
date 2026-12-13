#pragma once
// Rendering of the breathing app with M5GFX (phase 1).
// ONLY reads from the engine, never changes it. When switching to LVGL (phase 3)
// only this class gets replaced.

#include "apps/breath/BreathEngine.hpp"

class BreathView
{
public:
    void begin();  // once, when entering the app
    void render(const BreathEngine& engine);

private:
    // Dirty flags: only redraw when something visible has changed
    Phase mLastPhase = Phase::Hold2;
    int mLastRadius = -1;
};
