#pragma once

#include "Common.h"
#include <objbase.h>

namespace Sexy
{
    class DDImage;

    class SharedRenderTarget
    {
    public:
        DDImage* mImage;
        IUnknown* mScreenSurface;
        DWORD mLockHandle;

        class Pool
        {
            class Entry
            {
                DDImage* mImage;
                IUnknown* mScreenSurface;
                SharedRenderTarget* mLockOwner;
                std::string mLockDebugTag;
            };

            std::vector<Pool::Entry> mEntries;

        public:
            std::string GetInfoString();
        };

    public:
        SharedRenderTarget();
        // TODO: Implement
        DDImage* LockScreenImage(const char* theName);

        DDImage* Lock(int, int, ulong, const char*);
        bool Unlock();
    };
}
