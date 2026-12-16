#pragma once
// Workaround for M5GFX 0.3.1 on the M5Stack StopWatch: display stays black after a
// cold boot (power button), but works after a USB reset (e.g. right after flashing).
//
// Cause: after power-on the IO expander M5IOE1 needs several hundred ms before it
// answers on I2C. M5GFX's StopWatch power sequence (board_detect/m5/pmic_ops.hpp,
// stopwatch_power_on) waits at most 500 ms for it. If M5.begin() runs right at the
// start of setup(), that is not enough: the writes to the IOE1 are lost, G5 and G8
// stay unconfigured (high-Z), the AMOLED panel has no power while M5GFX sends its init
// commands, and it stays dark. Firmware that does other work before M5.begin() does
// not notice. After a USB reset the IOE1 keeps running and its state, so the bug is hidden.
//
// Evidence:
//   - IOE1 answered ~680 ms after setup() started its own wait (cold boot)
//   - a plain delay(1000) before M5.begin() also fixes it → time counts from power-on
//   - IOE1 reg 0x03 direction / 0x05 output (bit 0 = G1):
//       working: dir=9C out=9D   (G3, G4, G5, G8 outputs; G4, G5, G8 high)
//       broken:  dir=0C out=0C   (only G3/G4 – those are set again later by M5Unified)
//
// Repairing it after M5.begin() does not work: M5.Display.init() returns early once
// the board is known and never resends the panel init commands. So the fix runs
// BEFORE M5.begin() and only waits until the IOE1 answers – unlike a fixed delay it
// costs nothing after a USB reset and only as long as needed on a cold boot.
//
// Reported upstream: https://github.com/m5stack/M5GFX/issues/466 (tracked here in #16).
// Remove this file (and its call in setup()) once M5GFX handles the cold boot itself.
// To verify an upstream fix, use the minimal reproduction from the issue: M5.begin() as
// the first statement in setup(), then switch the device off/on with the power button.

#include <cstdint>

namespace board
{
// Call BEFORE M5.begin(). Returns how many ms it waited for the IOE1
// (0 = it was already running, e.g. after a USB reset; -1 = it never answered).
int32_t waitForIoExpander();
}  // namespace board
