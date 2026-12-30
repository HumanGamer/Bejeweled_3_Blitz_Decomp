#include "ResourceManager.h"

#include "AutoCrit.h"
#include "DDImage.h"
#include "ImageFont.h"
#include "ImageLib.h"
#include "PerfTimer.h"
#include "PIEffect.h"
#include "PopAnim.h"
#include "SexyAppBase.h"
#include "SoundManager.h"
#include "SysFont.h"
#include "XMLParser.h"

using namespace Sexy;

ResourceManagerInfo* Sexy::gResourceManagerInfo = nullptr;
AutoInitResourceGen2 Sexy::gAutoInitResourceGen2(
    "properties\\resources.xml",
    "..\\..\\..\\..\\..\\bin\\ResourceGen2.exe",
    "resprops\\resprops.txt",
    84);

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::ImageRes::DeleteResource()
{
	if (mResourceRef.HasResource())
		mResourceRef.Release();

	if (mGlobalPtr != nullptr)
		*((void**) mGlobalPtr) = nullptr;

	mImage.Release();
}

void ResourceManager::ImageRes::ApplyConfig()
{
	if (mResourceRef.HasResource())
		return;

	DDImage* aDDImage = (DDImage*) mImage;
	if (aDDImage == nullptr)
		return;

	aDDImage->mImageFlags = ImageFlag_None;
	if (mNoTriRep)
		aDDImage->mImageFlags = ImageFlag_NoTriRep;

	aDDImage->mNumRows = mRows;
	aDDImage->mNumCols = mCols;

	if (mDither16)
		aDDImage->mDither16 = true;

	if (mA4R4G4B4)
		aDDImage->mImageFlags |= ImageFlag_UseA4R4G4B4;

	if (mA8R8G8B8)
		aDDImage->mImageFlags |= ImageFlag_UseA8R8G8B8;

	if (mMinimizeSubdivisions)
		aDDImage->mImageFlags |= ImageFlag_MinimizeNumSubdivisions;

	if (mCubeMap)
		aDDImage->mImageFlags |= ImageFlag_CubeMap;
	else if (mVolumeMap)
		aDDImage->mImageFlags |= ImageFlag_VolumeMap;

	if (mAnimInfo.mAnimType != AnimType_None)
		aDDImage->mAnimInfo = new AnimInfo(mAnimInfo);

	aDDImage->CommitBits();
	aDDImage->mPurgeBits = mPurgeBits;

	if (mDDSurface)
	{
		SEXY_PERF_BEGIN("ResourceManager:DDSurface");

		aDDImage->CommitBits();

		if (!aDDImage->mHasAlpha)
		{
			aDDImage->mWantDDSurface = true;
			aDDImage->mPurgeBits = true;
		}

		SEXY_PERF_END("ResourceManager:DDSurface");
	}

	if (aDDImage->mPurgeBits)
		aDDImage->PurgeBits();
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::SoundRes::DeleteResource()
{
    // TODO: Implement
}

void ResourceManager::SoundRes::ApplyConfig()
{
	// TODO: Implement
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::FontRes::DeleteResource()
{
    // TODO: Implement
}

void ResourceManager::FontRes::ApplyConfig()
{
	// TODO: Implement
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::PopAnimRes::DeleteResource()
{
	if (mResourceRef.HasResource())
		mResourceRef.Release();
	else
		delete mPopAnim;

	mPopAnim = nullptr;

	if (mGlobalPtr != nullptr)
		*((void**) mGlobalPtr) = nullptr;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::PIEffectRes::DeleteResource()
{
	if (mResourceRef.HasResource())
		mResourceRef.Release();
	else
		delete mPIEffect;

	mPIEffect = nullptr;

	if (mGlobalPtr != nullptr)
		*((void**) mGlobalPtr) = nullptr;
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
    mBaseArtRes = 0;
    mCurArtRes = 0;

    mApp = theApp;
    mHasFailed = false;
    mXMLParser = nullptr;

    mAllowMissingProgramResources = false;
    mAllowAlreadyDefinedResources = false;
    mCurResGroupList = nullptr;

    mResGen2Version = 0;
    mReloadIdx = 0;
}

ResourceManager::~ResourceManager()
{
    for (int i = 0; i < Num_ResTypes; i++)
        DeleteMap(mResMaps[i]);
}

void ResourceManager::Deref(BaseRes *baseRes)
{
    baseRes->mRefCount--;
    if (baseRes->mRefCount == 0)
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

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::ParseCommonResource(XMLElement &theElement, BaseRes *theRes, ResMap &theMap)
{
	mHadAlreadyDefinedError = false;

	theRes->mParent = this;
	theRes->mGlobalPtr = nullptr;

	const SexyString &aPath = theElement.mAttributes[_S("path")];
	if (aPath.empty())
		return Fail("No path specified.");

	theRes->mXMLAttributes = theElement.mAttributes;
	theRes->mFromProgram = false;
	if (aPath[0]==_S('!'))
	{
		theRes->mPath = SexyStringToStringFast(aPath);
		if (aPath==_S("!program"))
			theRes->mFromProgram = true;
	}
	else
		theRes->mPath = mDefaultPath + SexyStringToStringFast(aPath);


	std::string anId;
	XMLParamMap::iterator anItr = theElement.mAttributes.find(_S("id"));
	if (anItr == theElement.mAttributes.end())
		anId = mDefaultIdPrefix + GetFileName(theRes->mPath,true);
	else
		anId = mDefaultIdPrefix + SexyStringToStringFast(anItr->second);

	theRes->mResGroup = mCurResGroup;
	theRes->mId = anId;

	std::pair<ResMap::iterator,bool> aRet = theMap.insert(ResMap::value_type(anId,theRes));
	if (!aRet.second)
	{
		mHadAlreadyDefinedError = true;
		return Fail("Resource already defined.");
	}

	mCurResGroupList->push_back(theRes);
	return true;
}

bool ResourceManager::ParseSoundResource(XMLElement &theElement)
{
	SoundRes *aRes = new SoundRes;
	aRes->mSoundId = -1;
	aRes->mVolume = -1;
	aRes->mPanning = 0;

	if (!ParseCommonResource(theElement, aRes, mResMaps[ResType_Sound]))
	{
		if (mHadAlreadyDefinedError && mAllowAlreadyDefinedResources)
		{
			mError = "";
			mHasFailed = false;
			SoundRes *oldRes = aRes;
			aRes = (SoundRes*)mResMaps[ResType_Sound][oldRes->mId];
			aRes->mPath = oldRes->mPath;
			aRes->mXMLAttributes = oldRes->mXMLAttributes;
			delete oldRes;
		}
		else
		{
			delete aRes;
			return false;
		}
	}

	XMLParamMap::iterator anItr;

	anItr = theElement.mAttributes.find(_S("volume"));
	if (anItr != theElement.mAttributes.end())
		sexysscanf(anItr->second.c_str(),_S("%lf"),&aRes->mVolume);

	anItr = theElement.mAttributes.find(_S("pan"));
	if (anItr != theElement.mAttributes.end())
		sexysscanf(anItr->second.c_str(),_S("%d"),&aRes->mPanning);

	aRes->ApplyConfig();
	aRes->mReloadIdx = mReloadIdx;

	return true;
}

static void ReadIntVector(const SexyString &theVal, std::vector<int> &theVector)
{
	theVector.clear();

	std::string::size_type aPos = 0;
	while (true)
	{
		theVector.push_back(sexyatoi(theVal.c_str()+aPos));
		aPos = theVal.find_first_of(_S(','),aPos);
		if (aPos==std::string::npos)
			break;

		aPos++;
	}
}

bool ResourceManager::ParseImageResource(XMLElement &theElement)
{
	ImageRes *aRes = new ImageRes;
	if (!ParseCommonResource(theElement, aRes, mResMaps[ResType_Image]))
	{
		if (mHadAlreadyDefinedError && mAllowAlreadyDefinedResources)
		{
			mError = "";
			mHasFailed = false;
			ImageRes *oldRes = aRes;
			aRes = (ImageRes*)mResMaps[ResType_Image][oldRes->mId];
			aRes->mPath = oldRes->mPath;
			aRes->mXMLAttributes = oldRes->mXMLAttributes;
			delete oldRes;
		}
		else
		{
			delete aRes;
			return false;
		}
	}

	aRes->mPalletize = theElement.mAttributes.find(_S("nopal")) == theElement.mAttributes.end();
	aRes->mA4R4G4B4 = theElement.mAttributes.find(_S("a4r4g4b4")) != theElement.mAttributes.end();
	aRes->mDDSurface = theElement.mAttributes.find(_S("ddsurface")) != theElement.mAttributes.end();
	aRes->mPurgeBits = (theElement.mAttributes.find(_S("nobits")) != theElement.mAttributes.end()) ||
		((mApp->Is3DAccelerated()) && (theElement.mAttributes.find(_S("nobits3d")) != theElement.mAttributes.end())) ||
		((!mApp->Is3DAccelerated()) && (theElement.mAttributes.find(_S("nobits2d")) != theElement.mAttributes.end()));
	aRes->mA8R8G8B8 = theElement.mAttributes.find(_S("a8r8g8b8")) != theElement.mAttributes.end();
	aRes->mDither16 = theElement.mAttributes.find(_S("dither16")) != theElement.mAttributes.end();
	aRes->mMinimizeSubdivisions = theElement.mAttributes.find(_S("minsubdivide")) != theElement.mAttributes.end();
	aRes->mAutoFindAlpha = theElement.mAttributes.find(_S("noalpha")) == theElement.mAttributes.end();
	aRes->mCubeMap = theElement.mAttributes.find(_S("cubemap")) != theElement.mAttributes.end();
	aRes->mVolumeMap = theElement.mAttributes.find(_S("volumemap")) != theElement.mAttributes.end();
	aRes->mNoTriRep = theElement.mAttributes.find(_S("notrirep")) != theElement.mAttributes.end() ||
					  theElement.mAttributes.find(_S("noquadrep")) == theElement.mAttributes.end();
	aRes->m2DBig = theElement.mAttributes.find(_S("2dbig")) != theElement.mAttributes.end();

	XMLParamMap::iterator anItr;
	anItr = theElement.mAttributes.find(_S("alphaimage"));
	if (anItr != theElement.mAttributes.end())
		aRes->mAlphaImage = mDefaultPath + SexyStringToStringFast(anItr->second);

	aRes->mAlphaColor = 0xFFFFFF;
	anItr = theElement.mAttributes.find(_S("alphacolor"));
	if (anItr != theElement.mAttributes.end())
		sexysscanf(anItr->second.c_str(),_S("%x"),&aRes->mAlphaColor);

	aRes->mOffset.mX = 0;
	aRes->mOffset.mY = 0;

	anItr = theElement.mAttributes.find(_S("x"));
	if (anItr != theElement.mAttributes.end())
		aRes->mOffset.mX = _wtoi(anItr->second.c_str());
	anItr = theElement.mAttributes.find(_S("y"));
	if (anItr != theElement.mAttributes.end())
		aRes->mOffset.mY = _wtoi(anItr->second.c_str());

	anItr = theElement.mAttributes.find(_S("variant"));
	if (anItr != theElement.mAttributes.end())
		aRes->mVariant = SexyStringToStringFast(anItr->second);

	anItr = theElement.mAttributes.find(_S("alphagrid"));
	if (anItr != theElement.mAttributes.end())
		aRes->mAlphaGridImage = mDefaultPath + SexyStringToStringFast(anItr->second);

	anItr = theElement.mAttributes.find(_S("rows"));
	if (anItr != theElement.mAttributes.end())
		aRes->mRows = sexyatoi(anItr->second.c_str());
	else
		aRes->mRows = 1;

	anItr = theElement.mAttributes.find(_S("cols"));
	if (anItr != theElement.mAttributes.end())
		aRes->mCols = sexyatoi(anItr->second.c_str());
	else
		aRes->mCols = 1;

	if (aRes->mCubeMap)
	{
		if (aRes->mCols * aRes->mRows != 6)
		{
			Fail("Invalid CubeMap definition; must have 6 cells (check rows & cols values).");
			return false;
		}
	}
	else if (aRes->mVolumeMap)
	{
		int cells = aRes->mCols * aRes->mRows;
		if (cells == 0 || ((cells - 1) & cells) != 0)
		{
			Fail("Invalid VolumeMap definition; must have a pow2 cell count (check rows & cols values).");
			return false;
		}
	}

	anItr = theElement.mAttributes.find(_S("anim"));
	AnimType anAnimType = AnimType_None;
	if (anItr != theElement.mAttributes.end())
	{
		const SexyChar *aType = anItr->second.c_str();

		if (sexystricmp(aType,_S("none"))==0) anAnimType = AnimType_None;
		else if (sexystricmp(aType,_S("once"))==0) anAnimType = AnimType_Once;
		else if (sexystricmp(aType,_S("loop"))==0) anAnimType = AnimType_Loop;
		else if (sexystricmp(aType,_S("pingpong"))==0) anAnimType = AnimType_PingPong;
		else
		{
			Fail("Invalid animation type.");
			return false;
		}
	}
	aRes->mAnimInfo.mAnimType = anAnimType;
	if (anAnimType != AnimType_None)
	{
		int aNumCels = max(aRes->mRows, aRes->mCols);
		int aBeginDelay = 0, anEndDelay = 0;

		anItr = theElement.mAttributes.find(_S("framedelay"));
		if (anItr != theElement.mAttributes.end())
			aRes->mAnimInfo.mFrameDelay = sexyatoi(anItr->second.c_str());

		anItr = theElement.mAttributes.find(_S("begindelay"));
		if (anItr != theElement.mAttributes.end())
			aBeginDelay = sexyatoi(anItr->second.c_str());

		anItr = theElement.mAttributes.find(_S("enddelay"));
		if (anItr != theElement.mAttributes.end())
			anEndDelay = sexyatoi(anItr->second.c_str());

		anItr = theElement.mAttributes.find(_S("perframedelay"));
		if (anItr != theElement.mAttributes.end())
			ReadIntVector(anItr->second,aRes->mAnimInfo.mPerFrameDelay);

		anItr = theElement.mAttributes.find(_S("framemap"));
		if (anItr != theElement.mAttributes.end())
			ReadIntVector(anItr->second,aRes->mAnimInfo.mFrameMap);

		aRes->mAnimInfo.Compute(aNumCels,aBeginDelay,anEndDelay);
	}

	aRes->ApplyConfig();
	aRes->mReloadIdx = mReloadIdx;

	return true;
}

bool ResourceManager::ParseFontResource(XMLElement &theElement)
{
	FontRes *aRes = new FontRes;
	aRes->mFont = nullptr;
	aRes->mImage = nullptr;

	if (!ParseCommonResource(theElement, aRes, mResMaps[ResType_Font]))
	{
		if (mHadAlreadyDefinedError && mAllowAlreadyDefinedResources)
		{
			mError = "";
			mHasFailed = false;
			FontRes *oldRes = aRes;
			aRes = (FontRes*)mResMaps[ResType_Font][oldRes->mId];
			aRes->mPath = oldRes->mPath;
			aRes->mXMLAttributes = oldRes->mXMLAttributes;
			delete oldRes;
		}
		else
		{
			delete aRes;
			return false;
		}
	}


	XMLParamMap::iterator anItr;
	anItr = theElement.mAttributes.find(_S("image"));
	if (anItr != theElement.mAttributes.end())
		aRes->mImagePath = SexyStringToStringFast(anItr->second);

	anItr = theElement.mAttributes.find(_S("tags"));
	if (anItr != theElement.mAttributes.end())
		aRes->mTags = SexyStringToStringFast(anItr->second);

	if (strncmp(aRes->mPath.c_str(),"!sys:",5)==0)
	{
		aRes->mSysFont = true;
		aRes->mPath = aRes->mPath.substr(5);

		anItr = theElement.mAttributes.find(_S("size"));
		if (anItr==theElement.mAttributes.end())
			return Fail("SysFont needs point size");

		aRes->mSize = sexyatoi(anItr->second.c_str());
		if (aRes->mSize<=0)
			return Fail("SysFont needs point size");

		aRes->mBold = theElement.mAttributes.find(_S("bold"))!=theElement.mAttributes.end();
		aRes->mItalic = theElement.mAttributes.find(_S("italic"))!=theElement.mAttributes.end();
		aRes->mShadow = theElement.mAttributes.find(_S("shadow"))!=theElement.mAttributes.end();
		aRes->mUnderline = theElement.mAttributes.find(_S("underline"))!=theElement.mAttributes.end();
	}
	else
		aRes->mSysFont = false;

	aRes->ApplyConfig();
	aRes->mReloadIdx = mReloadIdx;

	return true;
}

bool ResourceManager::ParsePopAnimResource(XMLElement &theElement)
{
	PopAnimRes *aRes = new PopAnimRes;
	if (!ParseCommonResource(theElement, aRes, mResMaps[ResType_PopAnim]))
	{
		if (mHadAlreadyDefinedError && mAllowAlreadyDefinedResources)
		{
			mError = "";
			mHasFailed = false;
			PopAnimRes *oldRes = aRes;
			aRes = (PopAnimRes*)mResMaps[ResType_PopAnim][oldRes->mId];
			aRes->mPath = oldRes->mPath;
			aRes->mXMLAttributes = oldRes->mXMLAttributes;
			delete oldRes;
		}
		else
		{
			delete aRes;
			return false;
		}
	}

	aRes->ApplyConfig();
	aRes->mReloadIdx = mReloadIdx;

	return true;
}

bool ResourceManager::ParsePIEffectResource(XMLElement &theElement)
{
	PIEffectRes *aRes = new PIEffectRes;
	if (!ParseCommonResource(theElement, aRes, mResMaps[ResType_PIEffect]))
	{
		if (mHadAlreadyDefinedError && mAllowAlreadyDefinedResources)
		{
			mError = "";
			mHasFailed = false;
			PIEffectRes *oldRes = aRes;
			aRes = (PIEffectRes*)mResMaps[ResType_PIEffect][oldRes->mId];
			aRes->mPath = oldRes->mPath;
			aRes->mXMLAttributes = oldRes->mXMLAttributes;
			delete oldRes;
		}
		else
		{
			delete aRes;
			return false;
		}
	}

	aRes->ApplyConfig();
	aRes->mReloadIdx = mReloadIdx;

	return true;
}

bool ResourceManager::ParseSetDefaults(XMLElement &theElement)
{
	XMLParamMap::iterator anItr;
	anItr = theElement.mAttributes.find(_S("path"));
	if (anItr != theElement.mAttributes.end())
		mDefaultPath = RemoveTrailingSlash(SexyStringToStringFast(anItr->second)) + '/';

	anItr = theElement.mAttributes.find(_S("idprefix"));
	if (anItr != theElement.mAttributes.end())
		mDefaultIdPrefix = RemoveTrailingSlash(SexyStringToStringFast(anItr->second));

	return true;
}

bool ResourceManager::ParseResources()
{
    for (;;)
    {
        XMLElement aXMLElement;
        if (!mXMLParser->NextElement(&aXMLElement))
            return false;

        if (aXMLElement.mType == XMLElement::TYPE_START)
        {
            if (aXMLElement.mValue == _S("Image"))
            {
                if (!ParseImageResource(aXMLElement))
                    return false;

                if (!mXMLParser->NextElement(&aXMLElement))
                    return false;

                if (aXMLElement.mType != XMLElement::TYPE_END)
                    return Fail("Unexpected element found.");
            }
            else if (aXMLElement.mValue == _S("Sound"))
            {
                if (!ParseSoundResource(aXMLElement))
                    return false;

                if (!mXMLParser->NextElement(&aXMLElement))
                    return false;

                if (aXMLElement.mType != XMLElement::TYPE_END)
                    return Fail("Unexpected element found.");
            }
            else if (aXMLElement.mValue == _S("Font"))
            {
                if (!ParseFontResource(aXMLElement))
                    return false;

                if (!mXMLParser->NextElement(&aXMLElement))
                    return false;

                if (aXMLElement.mType != XMLElement::TYPE_END)
                    return Fail("Unexpected element found.");
            }
            else if (aXMLElement.mValue == _S("PopAnim"))
            {
                if (!ParsePopAnimResource(aXMLElement))
                    return false;

                if (!mXMLParser->NextElement(&aXMLElement))
                    return false;

                if (aXMLElement.mType != XMLElement::TYPE_END)
                    return Fail("Unexpected element found.");
            }
            else if (aXMLElement.mValue == _S("PIEffect"))
            {
                if (!ParsePIEffectResource(aXMLElement))
                    return false;

                if (!mXMLParser->NextElement(&aXMLElement))
                    return false;

                if (aXMLElement.mType != XMLElement::TYPE_END)
                    return Fail("Unexpected element found.");
            }
            else if (aXMLElement.mValue == _S("SetDefaults"))
            {
                if (!ParseSetDefaults(aXMLElement))
                    return false;

                if (!mXMLParser->NextElement(&aXMLElement))
                    return false;

                if (aXMLElement.mType != XMLElement::TYPE_END)
                    return Fail("Unexpected element found.");
            }
            else
            {
                Fail("Invalid Section '" + SexyStringToStringFast(aXMLElement.mValue) + "'");
                return false;
            }
        }
        else if (aXMLElement.mType == XMLElement::TYPE_ELEMENT)
        {
            Fail("Element Not Expected '" + SexyStringToStringFast(aXMLElement.mValue) + "'");
            return false;
        }
        else if (aXMLElement.mType == XMLElement::TYPE_END)
        {
            return true;
        }
    }
}

bool ResourceManager::DoParseResources()
{
    if (!mXMLParser->HasFailed())
    {
        for (;;)
        {
            XMLElement aXMLElement;
            if (!mXMLParser->NextElement(&aXMLElement))
                break;

            if (aXMLElement.mType == XMLElement::TYPE_START)
            {
                if (aXMLElement.mValue == _S("Resources"))
                {
                    mCurResGroup = SexyStringToStringFast(aXMLElement.mAttributes[_S("id")]);
                    mCurResGroupList = &mResGroupMap[mCurResGroup];

                    if (mCurResGroup.empty())
                    {
                        Fail("No id specified.");
                        break;
                    }

                    if (!ParseResources())
                        break;
                }
                else
                {
                    Fail("Invalid Section '" + SexyStringToStringFast(aXMLElement.mValue) + "'");
                    break;
                }
            }
            else if (aXMLElement.mType == XMLElement::TYPE_ELEMENT)
            {
                Fail("Element Not Expected '" + SexyStringToStringFast(aXMLElement.mValue) + "'");
                break;
            }
        }
    }

    if (mXMLParser->HasFailed())
        Fail(SexyStringToStringFast(mXMLParser->GetErrorText()));

    delete mXMLParser;
    mXMLParser = nullptr;

    return !mHasFailed;
}

void ResourceManager::DeleteMap(ResMap &theMap)
{
    for (ResMap::iterator anItr = theMap.begin(); anItr != theMap.end(); ++anItr)
    {
        anItr->second->DeleteResource();
        delete anItr->second;
    }

    theMap.clear();
}

bool ResourceManager::ParseResourcesFile(const std::string &theFilename)
{
    if (gResourceManagerInfo != nullptr)
    {
        ResGen2InfoMap::iterator anItr = gResourceManagerInfo->mResGen2InfoMap.find(theFilename);

        if (anItr != gResourceManagerInfo->mResGen2InfoMap.end())
        {
            ResGen2Info& anInfo = anItr->second;
            InitResourceGen2(anInfo.mResGen2ExePath, anInfo.mResPropsUsed, anInfo.mResGen2Version);
        }
    }

    mLastXMLFileName = theFilename;

    mXMLParser = new XMLParser();
    if (!mXMLParser->OpenFile(theFilename))
        Fail("Resource file not found: " + theFilename);

    XMLElement aXMLElement;
    while (!mXMLParser->HasFailed())
    {
        if (!mXMLParser->NextElement(&aXMLElement))
            Fail(SexyStringToStringFast(mXMLParser->GetErrorText()));

        if (aXMLElement.mType == XMLElement::TYPE_START)
        {
            if (aXMLElement.mValue != _S("ResourceManifest"))
                break;
            else
                return DoParseResources();
        }
    }

    Fail("Expecting ResourceManifest tag");

    return DoParseResources();
}

bool ResourceManager::ReparseResourcesFile(const std::string &theFilename)
{
    bool oldDefined = mAllowAlreadyDefinedResources;
    mAllowAlreadyDefinedResources = true;
    mReloadIdx++;

    bool aResult = ParseResourcesFile(theFilename);

    for (int i = 0; i < Num_ResTypes; i++)
    {
        ResMap& map = mResMaps[i];
        for (ResMap::iterator anItr = map.begin(); anItr != map.end(); ++anItr)
        {
            BaseRes* res = anItr->second;
            if (res->mReloadIdx != mReloadIdx)
                res->DeleteResource();
        }
    }

    mAllowAlreadyDefinedResources = oldDefined;

    return aResult;
}

std::string ResourceManager::GetErrorText()
{
    return mError;
}

bool ResourceManager::HadError()
{
	return mHasFailed;
}

int	ResourceManager::GetNumResources(const std::string &theGroup, ResMap &theMap)
{
	if (theGroup.empty())
		return theMap.size();

	int aCount = 0;
	for (ResMap::iterator anItr = theMap.begin(); anItr != theMap.end(); ++anItr)
	{
		BaseRes *aRes = anItr->second;
		if (aRes->mResGroup==theGroup && !aRes->mFromProgram)
			++aCount;
	}

	return aCount;
}

void ResourceManager::DeleteResources(const std::string &theGroup)
{
	// TODO: Implement
}

ResourceManager::ResourceRef ResourceManager::GetImageRef(const std::string& theId)
{
	return GetResourceRef(ResType_Image, theId);
}

ResourceManager::ResourceRef ResourceManager::GetFontRef(const std::string& theId)
{
	return GetResourceRef(ResType_Font, theId);
}

ResourceManager::ResourceRef ResourceManager::GetSoundRef(const std::string& theId)
{
	return GetResourceRef(ResType_Sound, theId);
}

ResourceManager::ResourceRef ResourceManager::GetResourceRef(ResType type, const std::string& theId)
{
	BaseRes* aRes = GetBaseRes(type, theId);
	if (aRes == nullptr)
		return ResourceRef();

	return GetResourceRef(aRes);
}

ResourceManager::ResourceRef ResourceManager::GetResourceRef(BaseRes* theBaseRes)
{
	ResourceRef aResourceRef;
	aResourceRef.mBaseResP = theBaseRes;

	if (theBaseRes->mRefCount == 0)
	{
		bool fromProgram = false;
		DoLoadResource(theBaseRes, &fromProgram);
	}

	theBaseRes->mRefCount++;
	return aResourceRef;
}

bool ResourceManager::LoadAlphaGridImage(ImageRes *theRes, DDImage *theImage)
{
	// TODO: Implement
	return false;
}

bool ResourceManager::LoadAlphaImage(ImageRes *theRes, DDImage *theImage)
{
	// TODO: Implement
	return false;
}

bool ResourceManager::DoLoadImage(ImageRes *theRes)
{
	AutoCrit aCrit(mLoadCrit);

	std::string aPath = theRes->mPath;

	// Art-resolution path remap: "images\<base>\foo" -> "images\<cur>\foo"
	std::string aBaseArtDir = StrFormat("images\\%d\\", mBaseArtRes);
	if (strnicmp(theRes->mPath.c_str(), aBaseArtDir.c_str(), aBaseArtDir.length()) == 0 &&
		(!theRes->m2DBig || mApp->Is3DAccelerated()))
	{
		aPath = StrFormat("images\\%d\\%s", mCurArtRes, aPath.substr(aBaseArtDir.length()).c_str());
	}

	// Alias to another image resource
	if (strncmp(aPath.c_str(), "!ref:", 5) == 0)
	{
		std::string aRefName = aPath.substr(5);
		theRes->mResourceRef = GetImageRef(aRefName);
		SharedImageRef aSharedImageRef = theRes->mResourceRef;
		if (aSharedImageRef.operator->() == nullptr)
			return Fail("Ref Image not found: " + aRefName);

		theRes->mImage = aSharedImageRef;
		return true;
	}

	SEXY_PERF_BEGIN("ResourceManager:GetImage");

	// Try the already-loaded shared image, then the on-disk SexyCache
	bool fromCache = false;
	SharedImageRef aSharedImageRef = gSexyAppBase->CheckSharedImage(aPath, theRes->mVariant);
	if ((DDImage*) aSharedImageRef != nullptr)
	{
		fromCache = true;
	}
	else
	{
		DDImage* aCachedImage = DDImage::ReadFromCache(GetFullPath(aPath), "ResMan");
		if (aCachedImage != nullptr)
		{
			aSharedImageRef = gSexyAppBase->SetSharedImage(aPath, theRes->mVariant, aCachedImage, nullptr);
			theRes->mImage = aSharedImageRef;
			fromCache = true;
		}
	}

	SEXY_PERF_END("ResourceManager:GetImage");

	bool isNew = false;
	ImageLib::gAlphaComposeColor = theRes->mAlphaColor;
	bool aOldWriteToSexyCache = gSexyAppBase->mWriteToSexyCache;
	gSexyAppBase->mWriteToSexyCache = false;
	if (!fromCache)
		aSharedImageRef = gSexyAppBase->GetSharedImage(aPath, theRes->mVariant, &isNew, true);
	gSexyAppBase->mWriteToSexyCache = aOldWriteToSexyCache;
	ImageLib::gAlphaComposeColor = 0xFFFFFF;

	DDImage* aDDImage = (DDImage*) aSharedImageRef;

	if (aDDImage == nullptr)
		return Fail(StrFormat("Failed to load image: %s", aPath.c_str()));

	if (isNew)
	{
		if (!theRes->mAlphaImage.empty())
		{
			if (!LoadAlphaImage(theRes, aSharedImageRef))
				return false;
		}

		if (!theRes->mAlphaGridImage.empty())
		{
			if (!LoadAlphaGridImage(theRes, aSharedImageRef))
				return false;
		}
	}

	if (theRes->mPalletize && !fromCache)
	{
		SEXY_PERF_BEGIN("ResourceManager:Palletize");
		if (aDDImage->mSurface == nullptr)
			aDDImage->Palletize();
		else
			aDDImage->mWantPal = true;
		SEXY_PERF_END("ResourceManager:Palletize");
	}

	theRes->mImage = aSharedImageRef;
	theRes->ApplyConfig();

	if (theRes->mGlobalPtr != nullptr)
		*((void**) theRes->mGlobalPtr) = aDDImage;

	if (!fromCache)
		aDDImage->WriteToCache(GetFullPath(aPath), "ResMan");

	ResourceLoadedHook(theRes);
	return true;
}

bool ResourceManager::DoLoadSound(SoundRes* theRes)
{
	AutoCrit anAutoCrit(mLoadCrit);

	if (strncmp(theRes->mPath.c_str(), "!ref:", 5) == 0)
	{
		std::string aRefName = theRes->mPath.substr(5);
		theRes->mResourceRef = GetSoundRef(aRefName);

		int aSoundId = theRes->mResourceRef;
		if (aSoundId == -1)
			return Fail("Ref sound not found: " + aRefName);

		theRes->mSoundId = aSoundId;
		return true;
	}

	int aSoundId = mApp->mSoundManager->GetFreeSoundId();
	if (aSoundId < 0)
		return Fail("Out of free sound ids");

	if (!mApp->mSoundManager->LoadSound(aSoundId, theRes->mPath))
		return Fail(StrFormat("Failed to load sound: %s", theRes->mPath.c_str()));

	theRes->mSoundId = aSoundId;
	if (theRes->mGlobalPtr != nullptr)
		*(int*)theRes->mGlobalPtr = aSoundId;

	theRes->ApplyConfig();
	ResourceLoadedHook(theRes);
	return true;
}

bool ResourceManager::DoLoadFont(FontRes* theRes)
{
	AutoCrit aCrit(mLoadCrit);

	Font* aFont = nullptr;

	// Remap the path from the base art resolution to the current one
	std::string aPath = theRes->mPath;

	std::string aBasePath = StrFormat("fonts\\%d\\", mBaseArtRes);
	if (strnicmp(theRes->mPath.c_str(), aBasePath.c_str(), aBasePath.length()) == 0)
		aPath = StrFormat("fonts\\%d\\%s", mCurArtRes, aPath.substr(aBasePath.length()).c_str());

	// A resolution-specific override, e.g. path1024="..."
	std::wstring aPathKey = StrFormat(L"path%d", mCurArtRes);
	if (theRes->mXMLAttributes.find(aPathKey) != theRes->mXMLAttributes.end())
		aPath = ToString(theRes->mXMLAttributes[aPathKey]);

	if (theRes->mSysFont)
	{
		bool bold = theRes->mBold, simulateBold = false;
		if (CheckFor98Mill())
		{
			simulateBold = bold;
			bold = false;
		}
		aFont = new SysFont(aPath, theRes->mSize, bold, theRes->mItalic, theRes->mUnderline);
		SysFont* aSysFont = (SysFont*)aFont;
		aSysFont->mDrawShadow = theRes->mShadow;
		aSysFont->mSimulateBold = simulateBold;
	}
	else if (theRes->mImagePath.empty())
	{
		if (strncmp(aPath.c_str(), "!ref:", 5) == 0)
		{
			std::string aRefName = aPath.substr(5);
			theRes->mResourceRef = GetFontRef(aRefName);
			Font* aRefFont = theRes->mResourceRef;	// ResourceRef::operator Font*()
			if (aRefFont == nullptr)
				return Fail("Ref Font not found: " + aRefName);

			aFont = theRes->mFont = aRefFont->Duplicate();
		}
		else
		{
			ImageFont* aCachedFont = ImageFont::ReadFromCache(GetFullPath(aPath), "ResMan");
			if (aCachedFont != nullptr)
				aFont = aCachedFont;
			else
			{
				ImageFont* anImageFont = new ImageFont(mApp, aPath);
				anImageFont->WriteToCache(GetFullPath(aPath), "ResMan");
				aFont = anImageFont;
			}
		}
	}
	else
	{
		Image* anImage = mApp->GetImage(theRes->mImagePath, true, true);
		if (anImage == nullptr)
			return Fail(StrFormat("Failed to load image: %s", theRes->mImagePath.c_str()));

		theRes->mImage = anImage;
		aFont = new ImageFont(anImage, aPath);
	}

	ImageFont* anImageFont = dynamic_cast<ImageFont*>(aFont);
	if (anImageFont != nullptr)
	{
		if (anImageFont->mFontData == nullptr || !anImageFont->mFontData->mInitialized)
		{
			delete aFont;
			return Fail(StrFormat("Failed to load font: %s", aPath.c_str()));
		}

		anImageFont->mTagVector.clear();
		anImageFont->mActiveListValid = false;

		if (!theRes->mTags.empty())
		{
			char aBuf[1024];
			strcpy(aBuf, theRes->mTags.c_str());
			const char* aPtr = strtok(aBuf, ", \r\n\t");
			while (aPtr != nullptr)
			{
				anImageFont->AddTag(aPtr);
				aPtr = strtok(nullptr, ", \r\n\t");
			}
			anImageFont->Prepare();
		}
	}

	theRes->mFont = aFont;
	if (theRes->mGlobalPtr != nullptr)
		*((void**) theRes->mGlobalPtr) = aFont;

	theRes->ApplyConfig();

	ResourceLoadedHook(theRes);
	return true;
}

bool ResourceManager::DoLoadPopAnim(PopAnimRes *theRes)
{
	AutoCrit aCrit(mLoadCrit);

	PopAnim* aPopAnim = new PopAnim(0, nullptr);

	// Scale art that comes from the base-resolution folder
	std::string aPrefix = StrFormat("images\\%d\\", mBaseArtRes);
	if (_strnicmp(theRes->mPath.c_str(), aPrefix.c_str(), aPrefix.length()) == 0)
	{
		aPopAnim->mImgScale = (float)mCurArtRes / mBaseArtRes;
		aPopAnim->mDrawScale = (float)mCurArtRes / mBaseArtRes;
	}

	aPopAnim->LoadFile(theRes->mPath);

	if (!aPopAnim->mError.empty())
	{
		Fail("PopAnim loading error: " + aPopAnim->mError + " on file " + theRes->mPath);
		delete aPopAnim;
		return false;
	}

	theRes->mPopAnim = aPopAnim;
	return true;
}

bool ResourceManager::DoLoadPIEffect(PIEffectRes *theRes)
{
	AutoCrit aCrit(mLoadCrit);

	PIEffect* aPIEffect = new PIEffect();
	aPIEffect->LoadEffect(theRes->mPath);

	if (!aPIEffect->mError.empty())
	{
		Fail("PIEffect loading error: " + aPIEffect->mError + " on file " + theRes->mPath);
		delete aPIEffect;
		return false;
	}

	theRes->mPIEffect = aPIEffect;
	return true;
}

bool ResourceManager::DoLoadResource(BaseRes *theRes, bool *success)
{
	*success = false;
	if (theRes->mFromProgram)
	{
		*success = true;
		return true;
	}

	switch (theRes->mType)
	{
		case ResType_Image:
			SEXY_AUTO_PERF("ResourceManager::DoLoadResource(ResType_Image)");
			return DoLoadImage((ImageRes*)theRes);
		case ResType_Sound:
			SEXY_AUTO_PERF("ResourceManager::DoLoadResource(ResType_Sound)");
			return DoLoadSound((SoundRes*)theRes);
		case ResType_Font:
			SEXY_AUTO_PERF("ResourceManager::DoLoadResource(ResType_Font)");
			return DoLoadFont((FontRes*)theRes);
		case ResType_PopAnim:
			SEXY_AUTO_PERF("ResourceManager::DoLoadResource(ResType_PopAnim)");
			return DoLoadPopAnim((PopAnimRes*)theRes);
		case ResType_PIEffect:
			SEXY_AUTO_PERF("ResourceManager::DoLoadResource(ResType_PIEffect)");
			return DoLoadPIEffect((PIEffectRes*)theRes);
		default:
			return false;
	}
}

int ResourceManager::GetNumResources(const std::string &theGroup)
{
	int aCount = 0;
	for (int i = 0; i < Num_ResTypes; i++)
	{
		aCount += GetNumResources(theGroup, mResMaps[i]);
	}

	return aCount;
}

bool ResourceManager::LoadNextResource()
{
	if (HadError())
		return false;

	if (mCurResGroupList == nullptr)
		return false;

	while (mCurResGroupListItr!=mCurResGroupList->end())
	{
		BaseRes *aRes = *mCurResGroupListItr++;

		bool success = true;
		bool result = true;
		if (aRes->mRefCount == 0)
			result = DoLoadResource(aRes, &success);

		aRes->mRefCount++;
		aRes->mDirectLoaded = true;

		if (!success)
			return result;
	}

	return false;
}

void ResourceManager::ResourceLoadedHook(BaseRes *theRes) {}

void ResourceManager::StartLoadResources(const std::string &theGroup)
{
	mError = "";
	mHasFailed = false;

	mCurResGroup = theGroup;
	mCurResGroupList = &mResGroupMap[theGroup];
	mCurResGroupListItr = mCurResGroupList->begin();
}

bool ResourceManager::LoadResources(const std::string &theGroup)
{
	mError = "";
	mHasFailed = false;
	StartLoadResources(theGroup);
	while (LoadNextResource()) {}

	if (!HadError())
	{
		mLoadedGroups.insert(theGroup);
		return true;
	}
	else
		return false;
}

void ResourceManager::DeleteImage(const std::string &theName)
{
	BaseRes* aRes = GetBaseRes(ResType_Image, theName);
	if ((aRes != nullptr) && (aRes->mDirectLoaded))
	{
		aRes->mDirectLoaded = false;
		Deref(aRes);
	}
}

SharedImageRef ResourceManager::LoadImage(const std::string &theName)
{
	AutoCrit anAutoCrit(mLoadCrit);

	ImageRes* aRes = (ImageRes*)GetBaseRes(ResType_Image, theName);
	if (aRes == nullptr)
		return nullptr;

	if (!aRes->mDirectLoaded)
	{
		aRes->mRefCount++;
		aRes->mDirectLoaded = true;
	}

	if ((DDImage*)aRes->mImage != nullptr)
		return aRes->mImage;

	if (aRes->mFromProgram)
		return nullptr;

	if (!DoLoadImage(aRes))
		return nullptr;

	return aRes->mImage;
}

void ResourceManager::DeleteSound(const std::string &theName)
{
	// TODO: Implement
}

int ResourceManager::LoadSound(const std::string &theName)
{
	// TODO: Implement
	return -1;
}

SharedImageRef ResourceManager::GetImage(const std::string &theId)
{
	ImageRes* aRes = (ImageRes*)GetBaseRes(ResType_Image, theId);
	if (aRes == nullptr)
		return nullptr;

	return aRes->mImage;
}

int ResourceManager::GetSound(const std::string &theId)
{
	// TODO: Implement
	return 0;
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

ResourceManager::ResourceRef ResourceManager::GetResourceRefFromPath(const std::string &thePath)
{
	std::string anUpperPath = Upper(thePath);

	for (int i = 0; i < Num_ResTypes; i++)
	{
		for (ResMap::iterator anItr = mResMaps[i].begin(); anItr != mResMaps[i].end(); ++anItr)
		{
			if (anUpperPath == Upper(anItr->second->mPath))
				return GetResourceRef(anItr->second);
		}
	}

	return {};
}

void ResourceManager::RegisterGlobalPtr(const std::string& theId, void* theGlobalPtr)
{
	for (int aResType = 0; aResType < Num_ResTypes; aResType++)
	{
		BaseRes* aRes = GetBaseRes(aResType, theId);
		if (aRes != nullptr)
		{
			aRes->mGlobalPtr = theGlobalPtr;
			mGlobalPtrToResMap[theGlobalPtr] = aRes;
		}
	}
}

Point& ResourceManager::GetImageOffset(const std::string& theId)
{
	static Point aEmptyPoint(0, 0);

	ImageRes* aRes = (ImageRes*)GetBaseRes(ResType_Image, theId);
	if (aRes == nullptr)
		return aEmptyPoint;

	return aRes->mOffset;
}

std::string ResourceManager::GetIdByPath(const std::string &thePath)
{
	std::string aPath = Upper(thePath);
	for (int i = 0; i < (int)aPath.length(); i++)
	{
		if (aPath[i] == '/')
			aPath[i] = '\\';
	}

	for (int aResType = 0; aResType < Num_ResTypes; aResType++)
	{
		ResMap::iterator anItr = mResMaps[aResType].begin();
		while (anItr != mResMaps[aResType].end())
		{
			if (Upper(anItr->second->mPath) == aPath)
				return anItr->second->mId;
			++anItr;
		}
	}

	return "";
}

void ResourceManager::InitResourceGen2(const std::string &resGen2ExePath, const std::string &resPropsUsed, int resGen2Version)
{
    mResGen2ExePath = resGen2ExePath;
    mResGen2Version = resGen2Version;
    mResPropsUsed = resPropsUsed;
}

AutoInitResourceGen2::AutoInitResourceGen2(const std::string& theResourceXML, const std::string& theExePath, const std::string& theResPropsUsed, int theVersion)
{
    if (gResourceManagerInfo == nullptr)
        gResourceManagerInfo = new ResourceManagerInfo();

    ResGen2Info anInfo;
    anInfo.mResGen2ExePath = theExePath;
    anInfo.mResPropsUsed   = theResPropsUsed;
    anInfo.mResGen2Version = theVersion;

    gResourceManagerInfo->mResGen2InfoMap[theResourceXML] = anInfo;
}
