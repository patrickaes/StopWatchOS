#pragma once
// Rendering of the breathing app with M5GFX (phase 1).
// ONLY reads from the engine, never changes it. When switching to LVGL (phase 3)
// only this class gets replaced.

#include <M5Unified.h>

#include "apps/breath/BreathEngine.hpp"
#include "apps/breath/BreathTheme.hpp"

class BreathView
{
public:
    void begin();  // once, when entering the app (allocates the sprite)
    void end();    // when leaving the app (frees the sprite again)
    void render(const BreathEngine& engine,
                uint32_t nowMs);  // every frame, when the engine is running

    void setTheme(const BreathTheme& theme) { mTheme = theme; }

private:
    void pushFrame();
    lgfx::swap565_t mColors[256] = {};  // per radius: colour in display format

    // Off-screen buffer: everything is drawn here first and then sent to the display
    // in one go with pushSprite() → no flicker. Lives in PSRAM (see begin()).
    M5Canvas mCanvas{&M5.Display};

    // Dirty flags: only redraw when something visible has changed
    Phase mLastPhase = Phase::Hold2;
    float mLastRadius = -1.0f;
    uint32_t mLastVisitMs[256] = {};    // per radius: when was the ring here? 0 = never
    BreathTheme mTheme = cThemeAurora;  // default theme
    bool mStartScreenDrawn = false;     // the start screen only needs to be drawn once
};
