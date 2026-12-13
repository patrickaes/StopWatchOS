#include "apps/breath/BreathEngine.hpp"

// Your turn! (issue #4) Goal: `pio test -e native` turns green.
// The tests in test/test_breath_engine/ describe the expected behaviour.

void BreathEngine::start(const BreathPattern& p, uint32_t nowMs)
{
    // TODO(#4): store the pattern, set phase to In, set mPhaseStartMs/mNowMs,
    //       mRunning = true, mChanged = true
    (void)p;
    (void)nowMs;
}

void BreathEngine::stop()
{
    // TODO(#4)
}

bool BreathEngine::running() const
{
    return mRunning;
}

void BreathEngine::update(uint32_t nowMs)
{
    // TODO(#4):
    //   - do nothing unless mRunning
    //   - remember mNowMs
    //   - while (nowMs - mPhaseStartMs) >= duration of the current phase:
    //       mPhaseStartMs += duration   (← this prevents drift!)
    //       move to the next phase with duration > 0, mChanged = true
    //   - edge case: all-zero pattern → avoid an endless loop!
    (void)nowMs;
}

Phase BreathEngine::phase() const
{
    return mPhase;
}

float BreathEngine::progress() const
{
    // TODO(#4): elapsed time in the phase / phase duration, clamped to 0..1
    return 0.0f;
}

bool BreathEngine::phaseChanged()
{
    // TODO(#4): return the edge and reset it
    return false;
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
