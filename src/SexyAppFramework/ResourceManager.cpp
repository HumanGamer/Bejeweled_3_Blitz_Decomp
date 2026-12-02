#include "ResourceManager.h"

#include "SexyAppBase.h"
#include "SoundManager.h"
#include "XMLParser.h"

using namespace Sexy;

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::ImageRes::DeleteResource()
{
    // TODO: Implement
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::SoundRes::DeleteResource()
{
    // TODO: Implement
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::FontRes::DeleteResource()
{
    // TODO: Implement
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::PopAnimRes::DeleteResource()
{
    // TODO: Implement
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::PIEffectRes::DeleteResource()
{
    // TODO: Implement
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////

ResourceManager::ResourceRef::ResourceRef() : mBaseResP(nullptr) {}
ResourceManager::ResourceRef::ResourceRef(const ResourceRef& theRef)
{
    mBaseResP = theRef.mBaseResP;
    if (mBaseResP != nullptr)
        mBaseResP->mRefCount++;
}

ResourceManager::ResourceRef::~ResourceRef()
{
    Release();
}

ResourceManager::ResourceRef& ResourceManager::ResourceRef::operator=(const ResourceRef& theRef)
{
    Release();
    mBaseResP = theRef.mBaseResP;
    if (mBaseResP != nullptr)
        mBaseResP->mRefCount++;

    return *this;
}

bool ResourceManager::ResourceRef::HasResource() const
{
    return mBaseResP != nullptr;
}

void ResourceManager::ResourceRef::Release()
{
    if (mBaseResP != nullptr)
    {
        gSexyAppBase->mResourceManager->Deref(mBaseResP);
        mBaseResP = nullptr;
    }
}

ResourceManager::ResourceRef::operator SharedImageRef() const
{
    if (mBaseResP == nullptr || mBaseResP->mType != ResType_Image)
        return SharedImageRef(nullptr);
    else
        return SharedImageRef(((ImageRes*)mBaseResP)->mImage);
}

ResourceManager::ResourceRef::operator int() const
{
    if (mBaseResP != nullptr && mBaseResP->mType == ResType_Sound)
        return ((SoundRes*)mBaseResP)->mSoundId;
    else
        return 0;
}

ResourceManager::ResourceRef::operator Font *() const
{
    if (mBaseResP != nullptr && mBaseResP->mType == ResType_Font)
        return ((FontRes*)mBaseResP)->mFont;
    else
        return nullptr;
}

ResourceManager::ResourceRef::operator PIEffect *() const
{
    if (mBaseResP != nullptr && mBaseResP->mType == ResType_PIEffect)
        return ((PIEffectRes*)mBaseResP)->mPIEffect;
    else
        return nullptr;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////

ResourceManager::ResourceManager(SexyAppBase *theApp)
{
    // TODO: Implement
}

ResourceManager::~ResourceManager()
{
    // TODO: Implement
}

void ResourceManager::Deref(BaseRes *baseRes)
{
    baseRes->mRefCount--;
    if (baseRes->mRefCount == 1)
        baseRes->DeleteResource();
}

bool ResourceManager::Fail(const std::string& theErrorText)
{
    if (!mHasFailed)
    {
        mHasFailed = true;
        if (mXMLParser == nullptr)
        {
            mError = theErrorText;
            return false;
        }

        int aLineNum = mXMLParser->GetCurrentLineNum();

        char aLineNumStr[16];
        sprintf(aLineNumStr, "%d", aLineNum);

        mError = theErrorText;

        if (aLineNum > 0)
            mError += std::string(" on Line ") + aLineNumStr;

        if (!mXMLParser->GetFileName().empty())
            mError += " in File '" + mXMLParser->GetFileName() + "'";
    }

    return false;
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

ResourceManager::BaseRes* ResourceManager::GetBaseRes(int theType, const std::string &theId)
{
    ResMap::iterator anItr = mResMaps[theType].find(theId);
    if (anItr == mResMaps[theType].end())
        return nullptr;

    return anItr->second;
}

SharedImageRef ResourceManager::GetImageThrow(const std::string &theId, bool optional)
{
    ImageRes *aRes = (ImageRes*)GetBaseRes(ResType_Image, theId);
    if (aRes != nullptr)
    {
        if ((MemoryImage*) aRes->mImage != nullptr)
            return aRes->mImage;

        if (mAllowMissingProgramResources && aRes->mFromProgram)
            return nullptr;
    }
    else if (optional)
    {
        return nullptr;
    }

    Fail(StrFormat("Image resource not found: %s", theId.c_str()));
    throw ResourceManagerException(GetErrorText());
}

int ResourceManager::GetSoundThrow(const std::string &theId)
{
    SoundRes *aRes = (SoundRes*)GetBaseRes(ResType_Sound, theId);
    if (aRes != nullptr)
    {
        if (aRes->mSoundId != -1)
            return aRes->mSoundId;

        if (mAllowMissingProgramResources && aRes->mFromProgram)
            return -1;
    }

    Fail(StrFormat("Sound resource not found: %s", theId.c_str()));
    throw ResourceManagerException(GetErrorText());
}

Font* ResourceManager::GetFontThrow(const std::string &theId)
{
    FontRes *aRes = (FontRes*)GetBaseRes(ResType_Font, theId);
    if (aRes != nullptr)
    {
        if (aRes->mFont != nullptr)
            return aRes->mFont;

        if (mAllowMissingProgramResources && aRes->mFromProgram)
            return nullptr;
    }

    Fail(StrFormat("Font resource not found: %s", theId.c_str()));
    throw ResourceManagerException(GetErrorText());
}

PIEffect* ResourceManager::GetPIEffectThrow(const std::string &theId)
{
    PIEffectRes *aRes = (PIEffectRes*)GetBaseRes(ResType_PIEffect, theId);
    if (aRes != nullptr)
    {
        if (aRes->mPIEffect != nullptr)
            return aRes->mPIEffect;

        if (mAllowMissingProgramResources && aRes->mFromProgram)
            return nullptr;
    }

    Fail(StrFormat("PIEffect resource not found: %s", theId.c_str()));
    throw ResourceManagerException(GetErrorText());
}

PopAnim *ResourceManager::GetPopAnimThrow(const std::string &theId)
{
    PopAnimRes *aRes = (PopAnimRes*)GetBaseRes(ResType_PopAnim, theId);
    if (aRes != nullptr)
    {
        if (aRes->mPopAnim != nullptr)
            return aRes->mPopAnim;

        if (mAllowMissingProgramResources && aRes->mFromProgram)
            return nullptr;
    }

    Fail(StrFormat("PopAnim resource not found: %s", theId.c_str()));
    throw ResourceManagerException(GetErrorText());
}

void Sexy::InitResourceManager(ResourceManager *theManager)
{
    // TODO: Implement
}
