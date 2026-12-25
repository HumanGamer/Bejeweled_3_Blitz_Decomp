#include "SharedRenderTarget.h"

using namespace Sexy;

std::string SharedRenderTarget::Pool::GetInfoString()
{
    // TODO: Implement
    return "";
}

SharedRenderTarget::SharedRenderTarget()
{
    mImage = nullptr;
    mScreenSurface = nullptr;
    mLockHandle = 0;
}

DDImage *SharedRenderTarget::LockScreenImage(const char *theName)
{
    // TODO: Implement
    return nullptr;
}

DDImage *SharedRenderTarget::Lock(int, int, ulong, const char *)
{
    // TODO: Implement
    return nullptr;
}

bool SharedRenderTarget::Unlock()
{
    // TODO: Implement
    return false;
}
