#include "SexyCache.h"

using namespace Sexy;

SexyCache Sexy::gSexyCache;

SexyCache::SexyCache()
{
    // TODO: Implement
    mSexyCacheMessage = 0;
    // TODO: Implement
}

SexyCache::~SexyCache() = default;

void SexyCache::SetFileDeps(const std::string& thePath, const std::string& theName, const std::string& theDepPath)
{
    // TODO: Implement
}

void* SexyCache::AllocSetData(const std::string& thePath, const std::string& theName, int theSize)
{
    // TODO: Implement
    return nullptr;
}

bool SexyCache::SetData(void* theData)
{
    // TODO: Implement
    return false;
}

void SexyCache::FreeSetData(void* theData)
{
    // TODO: Implement
}

bool SexyCache::GetData(const std::string& thePath, const std::string& theName, void** theData, int* theDataSize)
{
    // TODO: Implement
    return false;
}

void SexyCache::FreeGetData(void* theData)
{
    // TODO: Implement
}

bool SexyCache::Connected()
{
    return gSexyCache.mSexyCacheMessage != 0;
}
