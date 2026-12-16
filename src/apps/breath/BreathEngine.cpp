#include "apps/breath/BreathEngine.hpp"

#include <algorithm>

// The tests in test/test_breath_engine/ describe the expected behaviour.

void BreathEngine::start(const BreathPattern& p, uint32_t nowMs)
{
    mPattern = p;
    mPhase = Phase::In;
    mPhaseStartMs = nowMs;
    mNowMs = nowMs;
    mRunning = true;
    mChanged = true;
}

void BreathEngine::stop()
{
    mRunning = false;
}

bool BreathEngine::running() const
{
    return mRunning;
}

void BreathEngine::update(uint32_t nowMs)
{
    // `while`, not `if`: after a long pause several phases may be over at once.
    // The next phase starts at the previous *planned* boundary
    // (mPhaseStartMs += duration), not at nowMs – this prevents drift.
    // Comparing the unsigned difference keeps it safe across the millis() overflow.
    if (mRunning == true)
    {
        mNowMs = nowMs;
        while (nowMs - mPhaseStartMs >= durationOf(mPhase))
        {
            mPhaseStartMs += durationOf(mPhase);
            // move to the next phase with duration > 0
            Phase nextPhase = static_cast<Phase>((static_cast<uint8_t>(mPhase) + 1) % 4);
            while (durationOf(nextPhase) == 0 && nextPhase != mPhase)
            {
                nextPhase = static_cast<Phase>((static_cast<uint8_t>(nextPhase) + 1) % 4);
            }
            if (durationOf(nextPhase) == 0)
            {
                // search went full circle without finding a phase > 0:
                // all phases have duration 0, stop running
                mRunning = false;
                break;
            }
            mPhase = nextPhase;
            mChanged = true;
        }
    }
}

Phase BreathEngine::phase() const
{
    return mPhase;
}

float BreathEngine::progress() const
{
    // elapsed time in the phase / phase duration, clamped to 0..1
    const float elapsed = static_cast<float>(mNowMs - mPhaseStartMs);
    const float duration = static_cast<float>(durationOf(mPhase));
    if (duration <= 0.0f)
    {
        return 0.0f;  // all-zero pattern: no meaningful progress
    }
    // Normally < 1 anyway after update(); the clamp guards against calls
    // without a fresh update() (e.g. after stop() or a pattern change).
    // elapsed is computed unsigned, so it cannot become negative.
    return std::min(elapsed / duration, 1.0f);
}

bool BreathEngine::phaseChanged()
{
    // Edge, not level: true only once per change, then reset, so the caller
    // pulses once instead of on every loop until the next change.
    bool changed = mChanged;
    mChanged = false;
    return changed;
}

uint16_t BreathEngine::durationOf(Phase p) const
{
    switch (p)
    {
        case Phase::In: return mPattern.inMs;
        case Phase::Hold: return mPattern.holdMs;
        case Phase::Out: return mPattern.outMs;
        case Phase::Hold2: return mPattern.hold2Ms;
    }
    return 0;
}
