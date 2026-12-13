#pragma once
// Rhythm engine for breathing exercises (and later the metronome).
// PURE LOGIC: no Arduino, M5 or display headers! Time is passed in from outside
// (nowMs) – which makes the engine testable on the PC (test/test_breath_engine).
//
// Behaviour (see the tests as the specification):
//   - phases run In → Hold → Out → Hold2 → In …
//   - phases with a duration of 0 are skipped (e.g. pattern 4-0-6-0)
//   - no drift: the next phase boundary follows from the previous boundary,
//     not from the moment update() happened to be called
//   - safe across the millis() overflow (after ~49 days)

#include <cstdint>

struct BreathPattern
{
    uint16_t inMs;
    uint16_t holdMs;
    uint16_t outMs;
    uint16_t hold2Ms;
};

enum class Phase : uint8_t
{
    In,
    Hold,
    Out,
    Hold2
};

class BreathEngine
{
public:
    // Starts at Phase::In. Counts as a phase change (→ pulse right at the start).
    void start(const BreathPattern& p, uint32_t nowMs);
    void stop();
    bool running() const;

    // Advances the phases; may skip several phases at once if it has not
    // been called for a long time.
    void update(uint32_t nowMs);

    Phase phase() const;
    float progress() const;  // 0..1 within the current phase

    // true exactly once after each phase change (edge), then false
    // until the next change happens.
    bool phaseChanged();

private:
    uint16_t durationOf(Phase p) const;

    BreathPattern mPattern{};
    Phase mPhase = Phase::In;
    uint32_t mPhaseStartMs = 0;  // boundary at which the current phase began
    uint32_t mNowMs = 0;         // time of the last update() (for progress())
    bool mRunning = false;
    bool mChanged = false;
};
