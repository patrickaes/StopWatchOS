#include "board/DisplayPowerFix.hpp"

#include <M5Unified.h>

namespace board
{
namespace
{
// Internal I2C bus of the StopWatch (same values as M5GFX's esp32s3_board_data.hpp)
constexpr int cI2cPort = 1;
constexpr int cPinSda = 47;
constexpr int cPinScl = 48;
constexpr uint32_t cI2cFreq = 100000;

constexpr uint8_t cIoe1Addr = 0x4F;    // IO expander (display power, resets, codec …)
constexpr uint8_t cIoe1AnyReg = 0x03;  // any register will do to check it answers

constexpr uint32_t cIoe1TimeoutMs = 2000;  // measured ~700 ms after power-on; keep margin

bool ioe1Answers()
{
    return lgfx::i2c::readRegister8(cI2cPort, cIoe1Addr, cIoe1AnyReg, cI2cFreq).has_value();
}
}  // namespace

int32_t waitForIoExpander()
{
    if (lgfx::i2c::init(cI2cPort, cPinSda, cPinScl).has_error())
    {
        return -1;
    }

    // Only reads – the power sequence itself stays with M5GFX.
    const uint32_t start = millis();
    int32_t waitedMs = 0;
    while (!ioe1Answers())
    {
        if (millis() - start > cIoe1TimeoutMs)
        {
            waitedMs = -1;  // give up; M5.begin() runs anyway (display may stay black)
            break;
        }
        delay(5);
        waitedMs = static_cast<int32_t>(millis() - start);
    }

    // Hand the bus back untouched – M5.begin() sets it up itself.
    lgfx::i2c::release(cI2cPort);
    return waitedMs;
}

}  // namespace board
