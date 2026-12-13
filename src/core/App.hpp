#pragma once
// Base interface for all apps.
// An app typically connects an engine (pure logic) with a view (rendering).

#include "core/Event.hpp"
#include "core/ResourceRequest.hpp"

class App
{
public:
    virtual ~App() = default;

    virtual const char* name() const = 0;
    virtual ResourceRequest resources() const = 0;

    virtual void onEnter() = 0;                // app becomes active
    virtual void onLoop(uint32_t nowMs) = 0;   // logic update, called regularly
    virtual void onEvent(const Event& e) = 0;  // button, touch, IMU, BLE …
    virtual void onExit() = 0;                 // app is left
};
