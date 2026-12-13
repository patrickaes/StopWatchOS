#include "apps/breath/BreathApp.hpp"

#include "services/HapticsService.hpp"

ResourceRequest BreathApp::resources() const
{
    ResourceRequest r;
    r.display = true;
    r.cpuMhz = 80;  // the breathing animation needs little computing power
    return r;
}

void BreathApp::onEnter()
{
    mView.begin();
}

void BreathApp::onLoop(uint32_t nowMs)
{
    mEngine.update(nowMs);

    if (mEngine.phaseChanged())
    {
        mHaptics.pulse(nowMs);
        // TODO(#8): optional short tone via M5.Speaker (wrapped in an AudioService)
    }

    mView.render(mEngine);
}

void BreathApp::onEvent(const Event& e)
{
    switch (e.type)
    {
        case EventType::ButtonAClick:
            // Button A: start/stop
            if (mEngine.running())
            {
                mEngine.stop();
            }
            else
            {
                mEngine.start(mPattern, e.timeMs);
            }
            break;
        // TODO(#7): ButtonBClick → switch pattern
        // TODO(#9): ButtonAHold → display off (meditation with vibration only)
        default: break;
    }
}

void BreathApp::onExit()
{
    mEngine.stop();
}
