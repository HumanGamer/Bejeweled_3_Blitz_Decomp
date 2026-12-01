#include "ResourceManager.h"

using namespace Sexy;

ResourceManager::ResourceManager(SexyAppBase *theApp)
{
    // TODO: Implement
}

ResourceManager::~ResourceManager()
{
    // TODO: Implement
}

bool ResourceManager::ParseResourcesFile(const std::string &theFilename)
{
    // TODO: Implement
    return true;
}

std::string ResourceManager::GetErrorText()
{
    // TODO: Implement
    return "";
}

int ResourceManager::GetNumResources(const std::string &theGroup)
{
    // TODO: Implement
    return 0;
}

bool ResourceManager::LoadNextResource()
{
    // TODO: Implement
    return false;
}

void ResourceManager::StartLoadResources(const std::string &theGroup)
{
    // TODO: Implement
}

bool ResourceManager::LoadResources(const std::string &theGroup)
{
    // TODO: Implement
    return true;
}

SharedImageRef ResourceManager::GetImageThrow(const std::string &theId, bool optional)
{
    // TODO: Implement
    return nullptr;
}

int ResourceManager::GetSoundThrow(const std::string &theId)
{
    // TODO: Implement
    return 0;
}

Font* ResourceManager::GetFontThrow(const std::string &theId)
{
    // TODO: Implement
    return nullptr;
}

PIEffect* ResourceManager::GetPIEffectThrow(const std::string &theId)
{
    // TODO: Implement
    return nullptr;
}

void Sexy::InitResourceManager(ResourceManager *theManager)
{
    // TODO: Implement
}
