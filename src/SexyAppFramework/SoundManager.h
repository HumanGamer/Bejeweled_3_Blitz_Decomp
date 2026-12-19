#pragma once

#include <Windows.h>
#include "Common.h"

namespace Sexy
{
    class SoundInstance;

    class SoundManager
    {
    public:
        SoundManager() {}
        virtual ~SoundManager() {}

        // TODO: Implement

        virtual bool LoadSound(unsigned int theSfxID, const std::string& theFilename) = 0;
        virtual int LoadSound(const std::string& theFilename) = 0;
	    virtual void ReleaseSound(unsigned int theSfxID) = 0;

        virtual void SetVolume(uint theSfxID, double theVolume) = 0;
        virtual void SetVolume(double theVolume) = 0;
        // TODO: Implement

        virtual SoundInstance* GetSoundInstance(unsigned int theSfxID) = 0;

        // TODO: Implement

        virtual void StopAllSounds() = 0;
        virtual int GetFreeSoundId() = 0;

        // TODO: Implement
    };
}
