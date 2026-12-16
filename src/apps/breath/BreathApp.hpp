#pragma once
// Breathing app: connects BreathEngine (logic), BreathView (rendering) and haptics.

#include <M5Unified.h>

#include "apps/breath/BreathEngine.hpp"
#include "apps/breath/BreathView.hpp"
#include "core/App.hpp"

class HapticsService;

class BreathApp : public App
{
public:
    explicit BreathApp(HapticsService& haptics) : mHaptics(haptics) {}

    const char* name() const override { return "Breathe"; }
    ResourceRequest resources() const override;

    void onEnter() override;
    void onLoop(uint32_t nowMs) override;
    void onEvent(const Event& e) override;
    void onExit() override;

private:
    HapticsService& mHaptics;
    BreathEngine mEngine;
    BreathView mView;

    // 4-4-6-0 as the initial pattern. TODO(#7): make the pattern switchable via button (settings).
    BreathPattern mPattern{4000, 4000, 6000, 0};
};
