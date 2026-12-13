#pragma once
// Input events that the AppManager forwards to the active app.
// Deliberately free of Arduino/M5 headers so engines and tests can use it too.

#include <cstdint>

// TODO (later): TouchSwipe, ImuLift, ImuShake, BleDeviceSeen, BleDeviceLost …
enum class EventType : uint8_t
{
    None,
    ButtonAClick,  // short press of button A
    ButtonAHold,   // long press of button A
    ButtonBClick,
    ButtonBHold,
    TouchTap,  // x/y are set
};

struct Event
{
    EventType type = EventType::None;
    uint32_t timeMs = 0;  // timestamp (millis()) when the event occurred
    int16_t x = 0;        // touch events only
    int16_t y = 0;
};
