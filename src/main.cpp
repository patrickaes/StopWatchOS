// StopWatch OS – entry point
//
// main's job: initialise the hardware, wire up services and apps,
// translate input into events. No app logic here!

#include <M5Unified.h>

#include "apps/breath/BreathApp.hpp"
#include "core/AppManager.hpp"
#include "services/HapticsService.hpp"
#include "services/PowerService.hpp"

// All objects static → no heap, memory footprint known at compile time.
static PowerService power;
static HapticsService haptics;
static AppManager apps(power);
static BreathApp breathApp(haptics);

// Polls buttons and touch and translates them into events.
// TODO(#12) (principle 3): replace with interrupts/wake sources later so the CPU can sleep.
static void pollInput(uint32_t now)
{
    M5.update();

    auto send = [&](EventType t, int16_t x = 0, int16_t y = 0)
    {
        Event e;
        e.type = t;
        e.timeMs = now;
        e.x = x;
        e.y = y;
        apps.dispatch(e);
    };

    if (M5.BtnA.wasClicked())
    {
        Serial.printf("Button A clicked at %d ms\n", now);
        send(EventType::ButtonAClick);
    }
    if (M5.BtnA.wasHold())
    {
        Serial.printf("Button A held at %d ms\n", now);
        send(EventType::ButtonAHold);
    }
    if (M5.BtnB.wasClicked())
    {
        Serial.printf("Button B clicked at %d ms\n", now);
        send(EventType::ButtonBClick);
    }
    if (M5.BtnB.wasHold())
    {
        Serial.printf("Button B held at %d ms\n", now);
        send(EventType::ButtonBHold);
    }

    if (M5.Touch.getCount() > 0)
    {
        const auto& t = M5.Touch.getDetail();
        if (t.wasClicked())
        {  // consume the event so it doesn't repeat
            Serial.printf("Touch tap at %d ms\n", now);
            send(EventType::TouchTap, t.x, t.y);
        }
    }
}

void setup()
{
    auto cfg = M5.config();
    M5.begin(cfg);  // initialises PMIC, IO expander, display, touch and more

    // No while(!Serial) – otherwise the device hangs without USB (important for PPK2 measurements).
    // Note: a bounded wait does not help either – on the native USB port `Serial` reports
    // "connected" as soon as the host has enumerated the device, not when a monitor opens the port.
    Serial.begin(115200);
    Serial.printf("StopWatch OS – board ID %d\n", static_cast<int>(M5.getBoard()));

    M5.Display.setBrightness(80);  // dimmed: saves power on the AMOLED

    power.begin();
    apps.add(&breathApp);

    haptics.setEnabled(true);
    haptics.pulse(millis(), 100, 200);  // short pulse to indicate startup

    // start the first app (BreathApp) immediately; later we may add a launcher app to choose
    // between apps.
    apps.start(0);
}

void loop()
{
    const uint32_t now = millis();
    pollInput(now);
    haptics.update(now);
    apps.loop(now);

    // TODO(#12) (power): the fixed delay is only a placeholder. Later: light sleep
    // until the next event or the next frame.
    delay(10);
}
