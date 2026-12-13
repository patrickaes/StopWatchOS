#include "apps/breath/BreathView.hpp"

#include <M5Unified.h>

namespace
{
// The display is 466×466, but only the circle is visible → keep content towards the centre.
constexpr int cCx = 233;
constexpr int cCy = 233;

const char* phaseLabel(Phase p)
{
    switch (p)
    {
        case Phase::In: return "Breathe in";
        case Phase::Hold: return "Hold";
        case Phase::Out: return "Breathe out";
        case Phase::Hold2: return "Hold";
    }
    return "";
}
}  // namespace

void BreathView::begin()
{
    M5.Display.fillScreen(TFT_BLACK);  // AMOLED: black = pixel off = no current
    mLastPhase = Phase::Hold2;
    mLastRadius = -1;
}

void BreathView::render(const BreathEngine& engine)
{
    // Minimal version: only shows the phase name when it changes.
    if (engine.phase() != mLastPhase)
    {
        mLastPhase = engine.phase();
        M5.Display.fillScreen(TFT_BLACK);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
        M5.Display.setFont(&fonts::FreeSansBold18pt7b);
        M5.Display.drawString(phaseLabel(mLastPhase), cCx, cCy);
    }

    // TODO(#6): animate the breathing circle
    //   - radius from engine.progress(): grows during In, shrinks during Out, stays during Hold
    //   - only draw when the radius changes (mLastRadius)
    //   - against flicker: draw into an M5Canvas (sprite, in PSRAM) and output with pushSprite()
    //   - little lit area: prefer a ring (drawCircle/fillArc) over a filled circle
}
