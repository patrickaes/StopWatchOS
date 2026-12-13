#pragma once
// Central power policy: turns a ResourceRequest into hardware states.
// Keeps all power-related M5Unified/ESP-IDF calls in one place.

#include "core/ResourceRequest.hpp"

class PowerService
{
public:
    void begin();
    void apply(const ResourceRequest& req);

    // Display on/off (e.g. via button or timeout), independent of the app's request.
    void setDisplayOn(bool on);
    bool displayOn() const { return mDisplayOn; }

private:
    ResourceRequest mCurrent{};
    bool mDisplayOn = true;
};
