#include "apps/breath/BreathView.hpp"

// Your turn! (issue #6) Goal: a ring that grows while breathing in and shrinks while
// breathing out. The sprite plumbing (begin/end) is done; ringRadius() and render() are yours.

// The display is 466×466, but only the circle is visible → keep content towards the centre.
constexpr int cCx = 233;
constexpr int cCy = 233;

// Ring geometry: the outer radius breathes between cRMin and cRMax.
constexpr int cRMin = 80;       // wide enough that the phase label fits inside the ring
constexpr int cRMax = 180;      // stays well inside the round visible area (233)
constexpr int cRingWidth = 10;  // thin ring = few lit pixels = little current on AMOLED

// The sprite only covers the ring's bounding box, not the whole screen:
// 361×361×2 bytes ≈ 255 KB instead of 466×466×2 ≈ 425 KB.
constexpr int cSpriteSize = 2 * cRMax + 1;
constexpr int cSpriteCenter = cRMax;  // ring centre in sprite coordinates

static const char* phaseLabel(Phase p)
{
    switch (p)
    {
        case Phase::In: return "Breathe\n in";
        case Phase::Hold: return "Hold";
        case Phase::Out: return "Breathe\n out";
        case Phase::Hold2: return "Hold";
    }
    return "";
}

// Maps the engine state to the ring's outer radius (cRMin..cRMax).
static int ringRadius(Phase phase, float progress)
{
    int currentRadius = cRMin;

    switch (phase)
    {
        case Phase::In:
            currentRadius = cRMin + static_cast<int>(lroundf((cRMax - cRMin) * progress));
            break;
        case Phase::Hold: currentRadius = cRMax; break;
        case Phase::Out:
            currentRadius = cRMax - static_cast<int>(lroundf((cRMax - cRMin) * progress));
            break;
        case Phase::Hold2: currentRadius = cRMin; break;
    }

    return currentRadius;
}

void BreathView::begin()
{
    M5.Display.fillScreen(TFT_BLACK);  // AMOLED: black = pixel off = no current

    // ~255 KB do not fit comfortably into internal RAM → put the sprite into PSRAM.
    mCanvas.setPsram(true);
    if (mCanvas.createSprite(cSpriteSize, cSpriteSize) == nullptr)
    {
        // Drawing on a failed sprite is a harmless no-op, the screen just stays black.
        Serial.println("BreathView: createSprite failed (out of PSRAM?)");
    }
    mCanvas.setTextDatum(middle_center);
    mCanvas.setFont(&fonts::FreeSansBold18pt7b);
    mCanvas.setTextColor(TFT_WHITE);  // no background colour: the canvas is cleared every frame

    mLastPhase = Phase::Hold2;
    mLastRadius = -1;  // forces the first frame
}

void BreathView::end()
{
    mCanvas.deleteSprite();  // give the PSRAM back to other apps
}

void BreathView::render(const BreathEngine& engine)
{
    // TODO(#6):
    //   1. r = ringRadius(engine.phase(), engine.progress())
    //   2. dirty check: return early if neither r nor the phase changed
    //      (compare with mLastRadius / mLastPhase, then remember the new values)
    //   3. draw the whole frame into mCanvas – NOT into M5.Display:
    //        mCanvas.fillSprite(TFT_BLACK);
    //        ring:  mCanvas.fillArc(cSpriteCenter, cSpriteCenter, r - cRingWidth, r, 0, 360,
    //        colour); label: mCanvas.drawString(phaseLabel(...), cSpriteCenter, cSpriteCenter);
    //   4. send it to the display in one go (this is what prevents the flicker):
    //        mCanvas.pushSprite(cCx - cSpriteCenter, cCy - cSpriteCenter);
    //
    //   Ideas once it works: a colour per phase, a dimmer ring while holding.
    if (engine.running() == true)
    {
        const int newRadius = ringRadius(engine.phase(), engine.progress());
        const Phase newPhase = engine.phase();
        if ((newRadius != mLastRadius) || (newPhase != mLastPhase))
        {
            mLastRadius = newRadius;
            mLastPhase = newPhase;

            mCanvas.fillSprite(TFT_BLACK);
            mCanvas.fillArc(cSpriteCenter, cSpriteCenter, newRadius - cRingWidth, newRadius, 0, 360,
                            TFT_WHITE);
            mCanvas.drawString(phaseLabel(engine.phase()), cSpriteCenter, cSpriteCenter);
            mCanvas.pushSprite(cCx - cSpriteCenter, cCy - cSpriteCenter);
        }
    }
    else
    {
        // show buttons: A = Start, B = settings
        mCanvas.fillSprite(TFT_BLACK);
        mCanvas.drawString("Start", cSpriteCenter, cSpriteCenter);

        mCanvas.pushSprite(cCx - cSpriteCenter, cCy - cSpriteCenter);
    }
}
