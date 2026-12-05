#pragma once

#include "Common.h"
#include "CritSect.h"

namespace Sexy
{
    typedef std::map<void*, void*> AllocDataMap;

    struct SexyCacheData
    {
        int mVersion;
        HWND mHWnd;
        int mCachedItemCount;
        int mCacheSize;
    };

    class SexyCache
    {
    public:
        CritSect mCritSect;
        SexyCacheData mSexyCacheData;
        DWORD mSexyCacheMessage;
        AllocDataMap mAllocDataMap;

    public:
        SexyCache();
        ~SexyCache();

        void SetFileDeps(const std::string& thePath, const std::string& theName, const std::string& theDepPath);

        void* AllocSetData(const std::string& thePath, const std::string& theName, int theSize);
        bool SetData(void* theData);
        void FreeSetData(void* theData);

        bool GetData(const std::string& thePath, const std::string& theName, void** theData, int* theDataSize);
        void FreeGetData(void* theData);

        static bool Connected();
    };

    extern SexyCache gSexyCache;
}
