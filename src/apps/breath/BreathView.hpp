#pragma once
// Rendering of the breathing app with M5GFX (phase 1).
// ONLY reads from the engine, never changes it. When switching to LVGL (phase 3)
// only this class gets replaced.

#include <M5Unified.h>

#include "apps/breath/BreathEngine.hpp"

class BreathView
{
public:
    void begin();  // once, when entering the app (allocates the sprite)
    void end();    // when leaving the app (frees the sprite again)
    void render(const BreathEngine& engine);

private:
    // Off-screen buffer: everything is drawn here first and then sent to the display
    // in one go with pushSprite() → no flicker. Lives in PSRAM (see begin()).
    M5Canvas mCanvas{&M5.Display};

    // Dirty flags: only redraw when something visible has changed
    Phase mLastPhase = Phase::Hold2;
    int mLastRadius = -1;
};
