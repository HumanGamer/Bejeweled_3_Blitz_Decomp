#pragma once

#include "Common.h"
#include "SoundManager.h"

namespace Sexy
{
    class SoundInstance;

    class DSoundManager : public SoundManager
    {
        friend class DSoundInstance;
        friend class DSoundMusicInterface;

    public:
        DSoundManager(HWND theHWnd, bool haveFMod);
        virtual ~DSoundManager();

        bool LoadSound(unsigned int theSfxID, const std::string &theFilename) override;
        int LoadSound(const std::string &theFilename) override;
        void ReleaseSound(unsigned int theSfxID) override;

        void SetVolume(uint theSfxID, double theVolume) override;
        void SetVolume(double theVolume) override;

        SoundInstance *GetSoundInstance(unsigned int theSfxID) override;

        void StopAllSounds() override;
        int GetFreeSoundId() override;

        // TODO: Implement
    };
}