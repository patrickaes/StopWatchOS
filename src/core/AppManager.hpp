#pragma once
// Manages the registered apps, switches between them and forwards
// events and resource requests.

#include <cstddef>

#include "core/App.hpp"

class PowerService;

class AppManager
{
public:
    static constexpr size_t cMaxApps = 8;  // fixed size, no dynamic memory needed

    explicit AppManager(PowerService& power) : mPower(power) {}

    // Registers an app. Returns false if there is no room left.
    bool add(App* app);

    // Switches to the app with this index (onExit of the old one, onEnter of the new one).
    void start(size_t index);

    void loop(uint32_t nowMs);
    void dispatch(const Event& e);

    App* current() const { return mCurrent; }
    size_t count() const { return mCount; }

private:
    PowerService& mPower;
    App* mApps[cMaxApps] = {};
    size_t mCount = 0;
    App* mCurrent = nullptr;

    // TODO(#11): launcher as its own app, which e.g. ButtonBHold returns to.
};
