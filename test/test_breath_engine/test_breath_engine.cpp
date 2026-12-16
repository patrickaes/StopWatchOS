// Unit tests for the BreathEngine – run on the PC:  pio test -e native
// They are the specification: implement BreathEngine.cpp until all of them pass.

#include <unity.h>

#include "apps/breath/BreathEngine.hpp"

static BreathEngine eng;
static const BreathPattern c4466{4000, 4000, 6000, 6000};
static const BreathPattern c4060{4000, 0, 6000, 0};
static const BreathPattern c4000{4000, 0, 0, 0};

void setUp()
{
    eng = BreathEngine();
}
void tearDown()
{
}

void test_start_begins_with_inhale()
{
    eng.start(c4466, 1000);
    TEST_ASSERT_TRUE(eng.running());
    TEST_ASSERT_EQUAL(Phase::In, eng.phase());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, eng.progress());
}

void test_start_counts_as_phase_change()
{
    eng.start(c4466, 0);
    TEST_ASSERT_TRUE(eng.phaseChanged());
    TEST_ASSERT_FALSE(eng.phaseChanged());  // edge only once
}

void test_progress_halfway()
{
    eng.start(c4466, 0);
    eng.update(2000);
    TEST_ASSERT_EQUAL(Phase::In, eng.phase());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, eng.progress());
}

void test_switches_to_hold_after_inhale()
{
    eng.start(c4466, 0);
    eng.phaseChanged();  // consume the start edge
    eng.update(3999);
    TEST_ASSERT_EQUAL(Phase::In, eng.phase());
    TEST_ASSERT_FALSE(eng.phaseChanged());
    eng.update(4000);
    TEST_ASSERT_EQUAL(Phase::Hold, eng.phase());
    TEST_ASSERT_TRUE(eng.phaseChanged());
    TEST_ASSERT_FALSE(eng.phaseChanged());
}

void test_full_cycle_wraps_to_inhale()
{
    eng.start(c4466, 0);
    eng.update(4000);
    TEST_ASSERT_EQUAL(Phase::Hold, eng.phase());
    eng.update(8000);
    TEST_ASSERT_EQUAL(Phase::Out, eng.phase());
    eng.update(14000);
    TEST_ASSERT_EQUAL(Phase::Hold2, eng.phase());
    eng.update(20000);
    TEST_ASSERT_EQUAL(Phase::In, eng.phase());
}

void test_zero_length_phases_are_skipped()
{
    eng.start(c4060, 0);
    eng.update(4000);
    TEST_ASSERT_EQUAL(Phase::Out, eng.phase());  // Hold (0 ms) skipped
    eng.update(10000);
    TEST_ASSERT_EQUAL(Phase::In, eng.phase());  // Hold2 (0 ms) skipped
}

void test_no_drift_when_update_is_late()
{
    // Principle 2: a long frame must not shift the rhythm.
    eng.start(c4466, 0);
    eng.update(4300);  // called 300 ms late
    TEST_ASSERT_EQUAL(Phase::Hold, eng.phase());
    // Hold began at 4000, not at 4300 → progress 300/4000
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.075f, eng.progress());
    eng.update(7999);
    TEST_ASSERT_EQUAL(Phase::Hold, eng.phase());
    eng.update(8000);
    TEST_ASSERT_EQUAL(Phase::Out, eng.phase());
}

void test_catches_up_multiple_phases()
{
    // e.g. display off, no update() for a long time: the engine must still be right
    eng.start(c4466, 0);
    eng.update(15000);  // In(4) + Hold(4) + Out(6) = 14 s → in Hold2
    TEST_ASSERT_EQUAL(Phase::Hold2, eng.phase());
}

void test_stop()
{
    eng.start(c4466, 0);
    eng.stop();
    TEST_ASSERT_FALSE(eng.running());
    eng.update(5000);
    TEST_ASSERT_EQUAL(Phase::In, eng.phase());  // does not advance
}

void test_millis_overflow()
{
    const uint32_t t0 = 0xFFFFF000u;  // 4096 ms before the overflow
    eng.start(c4466, t0);
    eng.update(t0 + 4000);
    TEST_ASSERT_EQUAL(Phase::Hold, eng.phase());
    eng.update(t0 + 8000);  // after the overflow (value is small now)
    TEST_ASSERT_EQUAL(Phase::Out, eng.phase());
}

void test_all_zero_pattern_does_not_hang()
{
    eng.start(BreathPattern{0, 0, 0, 0}, 0);
    eng.update(1000);  // must not hang in an endless loop
    TEST_PASS();
}

void test_single_phase_pattern_repeats()
{
    // e.g. a metronome: only one phase > 0 → it must restart, not stop
    eng.start(c4000, 0);
    eng.phaseChanged();  // consume the start edge

    eng.update(3999);
    TEST_ASSERT_FALSE(eng.phaseChanged());

    eng.update(4000);  // next beat begins
    TEST_ASSERT_TRUE(eng.running());
    TEST_ASSERT_EQUAL(Phase::In, eng.phase());
    TEST_ASSERT_TRUE(eng.phaseChanged());                   // new pulse
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, eng.progress());  // progress back at 0

    eng.update(8000);  // and once more
    TEST_ASSERT_TRUE(eng.phaseChanged());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_start_begins_with_inhale);
    RUN_TEST(test_start_counts_as_phase_change);
    RUN_TEST(test_progress_halfway);
    RUN_TEST(test_switches_to_hold_after_inhale);
    RUN_TEST(test_full_cycle_wraps_to_inhale);
    RUN_TEST(test_zero_length_phases_are_skipped);
    RUN_TEST(test_no_drift_when_update_is_late);
    RUN_TEST(test_catches_up_multiple_phases);
    RUN_TEST(test_stop);
    RUN_TEST(test_millis_overflow);
    RUN_TEST(test_all_zero_pattern_does_not_hang);
    RUN_TEST(test_single_phase_pattern_repeats);
    return UNITY_END();
}
