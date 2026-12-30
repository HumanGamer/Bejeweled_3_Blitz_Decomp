#pragma once

#include "Common.h"

#include <cstdlib>
#include <new>

namespace Sexy
{
    template<typename T>
    class ObjectPool
    {
    public:
        int mNumPools;
        int mNumAvailObjects;
        uchar** mDataPools;
        int** mFreeIndicesPools;
        int mChunkSize;

    public:
        ObjectPool();
        ~ObjectPool();

        void GrowPool();
        T* Alloc();
        void Free(T* thePtr);
    };

    template<typename T>
    ObjectPool<T>::ObjectPool()
    {
        mNumPools = 0;
        mNumAvailObjects = 0;
        mDataPools = nullptr;
        mFreeIndicesPools = nullptr;
        mChunkSize = sizeof(T);
    }

    // Live objects are not destroyed, only their memory is released
    template<typename T>
    ObjectPool<T>::~ObjectPool()
    {
        for (int i = 0; i < mNumPools; i++)
        {
            delete[] mDataPools[i];
            delete[] mFreeIndicesPools[i];
        }

        if (mDataPools != nullptr)
            free(mDataPools);

        if (mFreeIndicesPools != nullptr)
            free(mFreeIndicesPools);
    }

    // Only called when mNumAvailObjects is 0, so the new indices go at the start of the free stack (pool 0)
    template<typename T>
    void ObjectPool<T>::GrowPool()
    {
        int aNumPerPool = 0x8000 / mChunkSize;
        mNumAvailObjects += aNumPerPool;
        int aPool = mNumPools++;

        mDataPools = (uchar**)realloc(mDataPools, mNumPools * sizeof(uchar*));
        mDataPools[aPool] = new uchar[0x8000];

        mFreeIndicesPools = (int**)realloc(mFreeIndicesPools, mNumPools * sizeof(int*));
        mFreeIndicesPools[aPool] = new int[aNumPerPool];

        for (int i = 0; i < aNumPerPool; i++)
            mFreeIndicesPools[0][i] = aPool * aNumPerPool + i;
    }

    template<typename T>
    T* ObjectPool<T>::Alloc()
    {
        if (mNumAvailObjects == 0)
            GrowPool();

        int aNumPerPool = 0x8000 / mChunkSize;
        mNumAvailObjects--;
        int anIndex = mFreeIndicesPools[mNumAvailObjects / aNumPerPool][mNumAvailObjects % aNumPerPool];

        return new (mDataPools[anIndex / aNumPerPool] + (anIndex % aNumPerPool) * mChunkSize) T();
    }

    template<typename T>
    void ObjectPool<T>::Free(T* thePtr)
    {
        int aNumPerPool = 0x8000 / mChunkSize;

        for (int i = mNumPools - 1; i >= 0; i--)
        {
            int anOffset = (int)((uchar*)thePtr - mDataPools[i]);

            if (anOffset >= 0 && anOffset < 0x8000)
            {
                mFreeIndicesPools[mNumAvailObjects / aNumPerPool][mNumAvailObjects % aNumPerPool] =
                    i * aNumPerPool + anOffset / mChunkSize;
                mNumAvailObjects++;
                break;
            }
        }

        thePtr->~T();
    }
}
