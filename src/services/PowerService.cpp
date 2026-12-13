#include "services/PowerService.hpp"

#include <M5Unified.h>

void PowerService::begin()
{
    // TODO(#12) (power, section 5): automatic light sleep + frequency scaling
    //   esp_pm_config_t cfg = {};
    //   cfg.max_freq_mhz = 240;
    //   cfg.min_freq_mhz = 80;
    //   cfg.light_sleep_enable = true;
    //   esp_pm_configure(&cfg);
    // Note: this needs CONFIG_PM_ENABLE in the Arduino core – check that first!
}

void PowerService::apply(const ResourceRequest& req)
{
    mCurrent = req;
    Serial.printf("[power] display=%d ble=%d wifi=%d audio=%d cpu=%luMHz\n", req.display, req.ble,
                  req.wifi, req.audio, static_cast<unsigned long>(req.cpuMhz));

    // TODO(#12): set the CPU clock → setCpuFrequencyMhz(req.cpuMhz)
    // TODO(#12): switch the display according to req.display → setDisplayOn(...)
    // TODO(#12): speaker only when req.audio → M5.Speaker.begin() / M5.Speaker.end()
    // TODO(#12): Wi-Fi/BLE off unless requested
    setDisplayOn(req.display);
}

void PowerService::setDisplayOn(bool on)
{
    mDisplayOn = on;
    // TODO(#12): with AMOLED, "off" saves the most. Try both and compare with the PPK2:
    //   M5.Display.sleep() / M5.Display.wakeup()   vs.   M5.Display.setBrightness(0)
    (void)on;
}
