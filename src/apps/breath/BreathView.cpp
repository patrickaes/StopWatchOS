#include "apps/breath/BreathView.hpp"

#include <algorithm>

// Ring that grows while breathing in and shrinks while breathing out.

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
        case Phase::In: return "In";
        case Phase::Hold: return "Hold";
        case Phase::Out: return "Out";
        case Phase::Hold2: return "Hold";
    }
    return "";
}

// Maps the engine state to the ring's outer radius (cRMin..cRMax).
static float ringRadius(Phase phase, float progress)
{
    float currentRadius = cRMin;
    float easedProgress = 0.5f - 0.5f * cosf(static_cast<float>(M_PI) * progress);  // ease in/out

    switch (phase)
    {
        case Phase::In: currentRadius = cRMin + (cRMax - cRMin) * easedProgress; break;
        case Phase::Hold: currentRadius = cRMax; break;
        case Phase::Out: currentRadius = cRMax - (cRMax - cRMin) * easedProgress; break;
        case Phase::Hold2: currentRadius = cRMin; break;
    }

    return currentRadius;
}

void BreathView::begin()
{
    M5.Display.fillScreen(TFT_BLACK);  // AMOLED: black = pixel off = no current

    mStartScreenDrawn = false;  // the start screen only needs to be drawn once

    mCanvas.setColorDepth(lgfx::color_depth_t::palette_8bit);
    // ~130 KB do not fit comfortably into internal RAM → put the sprite into PSRAM.
    mCanvas.setPsram(true);
    if (mCanvas.createSprite(cSpriteSize, cSpriteSize) == nullptr)
    {
        // Drawing on a failed sprite is a harmless no-op, the screen just stays black.
        Serial.println("BreathView: createSprite failed (out of PSRAM?)");
    }
    mCanvas.setTextDatum(middle_center);
    mCanvas.setFont(&fonts::FreeSansBold18pt7b);
    mCanvas.setTextColor(TFT_WHITE);  // no background colour: the canvas is cleared every frame

    mCanvas.fillSprite(0);
    for (int r = cRMax; r > 0; --r)
    {
        mCanvas.fillCircle(cSpriteCenter, cSpriteCenter, r, r);  // write number r into the pixels
    }

    mLastPhase = Phase::Hold2;
    mLastRadius = -1.0f;  // forces the first frame

    mColors[255] = lgfx::swap565_t(255, 255, 255);
}

void BreathView::end()
{
    mCanvas.deleteSprite();  // give the PSRAM back to other apps
}

constexpr int cLabelRadius = 65;  // always black, the ring never gets this small

static void drawLabel(M5Canvas& canvas, const char* text)
{
    canvas.fillCircle(cSpriteCenter, cSpriteCenter, cLabelRadius, 0);  // erase only the old text
    canvas.drawString(text, cSpriteCenter, cSpriteCenter);
}

static Rgb scaled(Rgb c, float scale)
{
    return Rgb{static_cast<uint8_t>(lroundf(c.r * scale)),
               static_cast<uint8_t>(lroundf(c.g * scale)),
               static_cast<uint8_t>(lroundf(c.b * scale))};
}

static Rgb brightest(Rgb a, Rgb b)
{
    return Rgb{std::max(a.r, b.r), std::max(a.g, b.g), std::max(a.b, b.b)};
}

void BreathView::render(const BreathEngine& engine, uint32_t nowMs)
{
    if (engine.running() == true)
    {
        const float newRadius = ringRadius(engine.phase(), engine.progress());
        const Phase newPhase = engine.phase();

        const int r = static_cast<int>(lroundf(newRadius));

        if (mLastRadius < 0)
        {
            mLastRadius = r;
        }

        if (r > mLastRadius)
        {
            for (int i = r; i > mLastRadius;
                 --i)  // stamp all radii between the previous and the current position
            {
                mLastVisitMs[i] = nowMs;  // mark the ring's current position
            }
        }
        else
        {
            for (int i = mLastRadius; i >= r;
                 --i)  // stamp all radii between the previous and the current position
            {
                mLastVisitMs[i] = nowMs;  // mark the ring's current position
            }
        }

        mLastRadius = newRadius;
        mLastPhase = newPhase;
        Rgb ringColor;
        if (newPhase == Phase::In || newPhase == Phase::Hold)
        {
            ringColor = mTheme.ringIn;
        }
        else
        {
            ringColor = mTheme.ringOut;
        }

        for (int i = 1; i <= cRMax; ++i)
        {
            Rgb c = {0, 0, 0};  // black

            if (mLastVisitMs[i] != 0)
            {
                uint32_t timeSinceLastVisit = nowMs - mLastVisitMs[i];

                if (timeSinceLastVisit < mTheme.trailMs)
                {
                    float fade = 1.0f - static_cast<float>(timeSinceLastVisit) / mTheme.trailMs;
                    fade = fade * fade;  // soft quadratic fade
                    c = scaled(mTheme.trail, fade);
                }
            }

            if (i == cRMin || i == cRMax)
            {
                c = brightest(c, scaled(ringColor, 0.28f));  // end positions
            }
            if (i > r - cRingWidth && i <= r)
            {
                c = ringColor;  // ring
            }

            mColors[i] = lgfx::swap565_t(c.r, c.g, c.b);
        }

        drawLabel(mCanvas, phaseLabel(newPhase));
        pushFrame();

        mStartScreenDrawn = false;  // forces a redraw of the start screen after stopping
    }
    else
    {
        // show buttons: A = Start, B = settings
        if (mStartScreenDrawn == false)
        {
            for (int i = 1; i <= cRMax; ++i)
            {
                mColors[i] = lgfx::swap565_t(0, 0, 0);  // hide the ring
                mLastVisitMs[i] = 0;                    // mark all radii as "never visited"
            }

            drawLabel(mCanvas, "Start");
            pushFrame();

            mLastRadius = -1.0f;  // forces a redraw on the next start
            mStartScreenDrawn = true;
        }
    }
}

void BreathView::pushFrame()
{
    static lgfx::swap565_t line[cSpriteSize];  // one finished row of pixels
    const uint8_t* map = static_cast<const uint8_t*>(mCanvas.getBuffer());
    if (map == nullptr)
    {
        return;  // createSprite failed
    }

    M5.Display.startWrite();
    for (int y = 0; y < cSpriteSize; ++y)
    {
        for (int x = 0; x < cSpriteSize; ++x)
        {
            line[x] = mColors[map[y * cSpriteSize + x]];
        }
        M5.Display.pushImage(cCx - cSpriteCenter, cCy - cSpriteCenter + y, cSpriteSize, 1, line);
    }
    M5.Display.endWrite();  // sends everything in one go
}
