#include "core/AppManager.hpp"

#include "services/PowerService.hpp"

bool AppManager::add(App* app)
{
    if (app == nullptr || mCount >= cMaxApps)
    {
        return false;
    }
    mApps[mCount++] = app;
    return true;
}

void AppManager::start(size_t index)
{
    if (index >= mCount)
    {
        return;
    }

    if (mCurrent != nullptr)
    {
        mCurrent->onExit();
    }
    mCurrent = mApps[index];

    // Switch resources first, then start the app – in onEnter() the app
    // should already find what it asked for.
    mPower.apply(mCurrent->resources());
    mCurrent->onEnter();
}

void AppManager::loop(uint32_t nowMs)
{
    if (mCurrent != nullptr)
    {
        mCurrent->onLoop(nowMs);
    }
}

void AppManager::dispatch(const Event& e)
{
    if (mCurrent != nullptr)
    {
        mCurrent->onEvent(e);
    }
}
