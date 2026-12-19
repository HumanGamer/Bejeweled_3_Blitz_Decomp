#include "DSoundManager.h"

using namespace Sexy;

DSoundManager::DSoundManager(HWND theHWnd, bool haveFMod)
{
    // TODO: Implement
}

DSoundManager::~DSoundManager()
{
    // TODO: Implement
}

bool DSoundManager::LoadSound(unsigned int theSfxID, const std::string &theFilename)
{
    // TODO: Implement
    return true;
}

int DSoundManager::LoadSound(const std::string &theFilename)
{
    // TODO: Implement
    return -1;
}

void DSoundManager::ReleaseSound(unsigned int theSfxID)
{
    // TODO: Implement
}

void DSoundManager::SetVolume(uint theSfxID, double theVolume)
{
    // TODO: Implement
}

void DSoundManager::SetVolume(double theVolume)
{
    // TODO: Implement
}

SoundInstance *DSoundManager::GetSoundInstance(unsigned int theSfxID)
{
    // TODO: Implement
    return nullptr;
}

void DSoundManager::StopAllSounds()
{
    // TODO: Implement
}

int DSoundManager::GetFreeSoundId()
{
    // TODO: Implement
    return 0;
}
