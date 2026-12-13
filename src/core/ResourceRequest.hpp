#pragma once
// What an app needs from the hardware. The AppManager passes this on to the
// PowerService, which switches off everything that is not needed (central power policy).

#include <cstdint>

struct ResourceRequest
{
    bool display = true;   // display on?
    bool ble = false;      // BLE scan needed?
    bool wifi = false;     // Wi-Fi needed?
    bool audio = false;    // speaker amplifier on?
    uint32_t cpuMhz = 80;  // requested CPU clock (80 / 160 / 240)
};
