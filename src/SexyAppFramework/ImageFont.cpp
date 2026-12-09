#include "ImageFont.h"

#include "AutoCrit.h"
#include "MemoryImage.h"

using namespace Sexy;

CharData::CharData()
{
    // TODO: Implement
}

int CharDataHashTable::GetBucketIndex(wchar_t theChar)
{
    // TODO: Implement
    return 0;
}

CharDataHashTable::CharDataHashTable()
{
    // TODO: Implement
}

CharDataHashTable::CharDataHashTable(const CharDataHashTable& theHashTable)
{
    // TODO: Implement
}

CharDataHashTable::~CharDataHashTable()
{
    // TODO: Implement
}

CharData *CharDataHashTable::GetCharData(wchar_t theChar, bool unknown)
{
    // TODO: Implement
    return nullptr;
}

FontLayer::FontLayer(FontData *theFontData)
{
    mOffset.mX = 0;
    mOffset.mY = 0;

    mFontData = theFontData;
    mDrawMode = -1;
    mSpacing = 0;
    mPointSize = 0;
    mAscent = 0;
    mAscentPadding = 0;
    mMinPointSize = -1;
    mMaxPointSize = -1;
    mHeight = 0;
    mDefaultHeight = 0;
    mColorMult = Color::White;
    mColorAdd = Color(0, 0, 0, 0);
    mLineSpacingOffset = 0;
    mBaseOrder = 0;
    mCharDataHashTable.mOrderedHash = ImageFont::mOrderedHash;
    mImageIsWhite = false;
    mUseAlphaCorrection = true;
}

FontLayer::FontLayer(const FontLayer &theFontLayer) :
    mFontData(theFontLayer.mFontData),
    mExtendedInfo(theFontLayer.mExtendedInfo),
    mLayerName(theFontLayer.mLayerName),
    mRequiredTags(theFontLayer.mRequiredTags),
    mExcludedTags(theFontLayer.mExcludedTags),
    mKerningData(theFontLayer.mKerningData),
    mCharDataHashTable(theFontLayer.mCharDataHashTable),
    mImage(theFontLayer.mImage),
    mDrawMode(theFontLayer.mDrawMode),
    mImageIsWhite(theFontLayer.mImageIsWhite),
    mOffset(theFontLayer.mOffset),
    mSpacing(theFontLayer.mSpacing),
    mMinPointSize(theFontLayer.mMinPointSize),
    mMaxPointSize(theFontLayer.mMaxPointSize),
    mPointSize(theFontLayer.mPointSize),
    mAscent(theFontLayer.mAscent),
    mAscentPadding(theFontLayer.mAscentPadding),
    mHeight(theFontLayer.mHeight),
    mDefaultHeight(theFontLayer.mDefaultHeight),
    mColorMult(theFontLayer.mColorMult),
    mColorAdd(theFontLayer.mColorAdd),
    mLineSpacingOffset(theFontLayer.mLineSpacingOffset),
    mBaseOrder(theFontLayer.mBaseOrder),
    mUseAlphaCorrection(theFontLayer.mUseAlphaCorrection) {}

CharData *FontLayer::GetCharData(wchar_t theChar)
{
    return mCharDataHashTable.GetCharData(theChar, false);
}

FontData::FontData()
{
    mInitialized = false;

    mApp = nullptr;
    mRefCount = 0;
    mDefaultPointSize = 0;
}

FontData::~FontData()
{
	// TODO: Implement
}

void FontData::Ref()
{
	mRefCount++;
}

void FontData::DeRef()
{
    if (--mRefCount == 0)
    {
        delete this;
    }
}

bool FontData::Error(const std::wstring& theError)
{
    if (mApp != nullptr)
    {
        std::wstring anErrorString = mFontErrorHeader + theError;

        if (!mCurrentLine.empty())
        {
            anErrorString += L" on Line " + StrFormat(L"%d:\r\n\r\n", mCurrentLineNum) + mCurrentLine;
        }

        mApp->Popup(anErrorString);
    }

    return false;
}

bool FontData::GetColorFromDataElement(DataElement *theElement, Color &theColor)
{
    // TODO: Implement
    return false;
}

bool FontData::DataToLayer(DataElement* theSource, FontLayer** theFontLayer)
{
    // TODO: Implement
    return false;
}

bool FontData::HandleCommand(const ListDataElement& theParams)
{
    // TODO: Implement
    return false;
}

bool FontData::Load(SexyAppBase* theSexyApp, const std::string& theFontDescFileName)
{
    if (mInitialized)
        return false;

    bool hasErrors = false;

    mApp = theSexyApp;
    mCurrentLine = L"";

    mFontErrorHeader = L"Font Descriptor Error in " + StringToWString(theFontDescFileName) + L"\r\n";

    mSourceFile = theFontDescFileName;

    mInitialized = LoadDescriptor(theFontDescFileName);

    return !hasErrors;
}

bool FontData::LoadLegacy(Image* theFontImage, const std::string& theFontDescFileName)
{
    if (mInitialized)
        return false;

    mFontLayerList.push_back(FontLayer(this));
    FontLayer* aFontLayer = &mFontLayerList.back();

    FontLayerMap::iterator anItr = mFontLayerMap.insert(FontLayerMap::value_type("MAIN", aFontLayer)).first;
    if (anItr == mFontLayerMap.end())
        return false;

    aFontLayer->mImage = (MemoryImage*) theFontImage;	// SharedImageRef::operator=(MemoryImage*)
    aFontLayer->mDefaultHeight = aFontLayer->mImage->GetHeight();
    aFontLayer->mAscent = aFontLayer->mImage->GetHeight();

    int aCharPos = 0;
    FILE* aStream = fopen(theFontDescFileName.c_str(), "r");

    if (aStream == nullptr)
        return false;

    mSourceFile = theFontDescFileName;

    fscanf(aStream, "%d%d", &aFontLayer->GetCharData(' ')->mWidth, &aFontLayer->mAscent);

    while (!feof(aStream))
    {
        char aBuf[2] = { 0, 0 }; // needed because fscanf will null terminate the string it reads
        int aWidth = 0;

        fscanf(aStream, "%1s%d", aBuf, &aWidth);
        char aChar = aBuf[0];

        if (aChar == 0)
            break;

        aFontLayer->GetCharData(aChar)->mImageRect = Rect(aCharPos, 0, aWidth, aFontLayer->mImage->GetHeight());
        aFontLayer->GetCharData(aChar)->mWidth = aWidth;

        aCharPos += aWidth;
    }

    char c;

    for (c = 'A'; c <= 'Z'; c++)
        if ((aFontLayer->GetCharData(c)->mWidth == 0) && (aFontLayer->GetCharData(c - 'A' + 'a')->mWidth != 0))
            mCharMap.insert(CharMap::value_type(c, c - 'A' + 'a'));

    for (c = 'a'; c <= 'z'; c++)
        if ((aFontLayer->GetCharData(c)->mWidth == 0) && (aFontLayer->GetCharData(c - 'a' + 'A')->mWidth != 0))
            mCharMap.insert(CharMap::value_type(c, c - 'a' + 'A'));

    mInitialized = true;
    fclose(aStream);

    return true;
}

bool ImageFont::mOrderedHash = false; // TODO: Should this be false or true by default?

ImageFont::ImageFont(SexyAppBase* theSexyApp, const std::string& theFontDescFileName)
{
	// Register this font with the app (gSexyAppBase->mImageFontSet, guarded by mCritSect)
	{
		AutoCrit anAutoCrit(gSexyAppBase->mCritSect);
		gSexyAppBase->mImageFontSet.insert(this);
	}

	mScale = 1.0;
	mWantAlphaCorrection = false;
	mFontData = new FontData();
	mFontData->Ref();

	// Cache file: "cached\<desc>.cfw2", either next to the game or under the AppData folder
	std::string aCachedName     = "cached\\" + theFontDescFileName + ".cfw2";
	std::string aCachedFileName = GetAppDataFolder() + aCachedName;

	Buffer aCacheBuffer;
	bool haveCache = false;
	if ((theSexyApp->ReadBufferFromFile(aCachedName, &aCacheBuffer, true) && aCacheBuffer.GetDataLen() >= 16) ||
		(theSexyApp->ReadBufferFromFile(aCachedFileName, &aCacheBuffer, true) && aCacheBuffer.GetDataLen() >= 16))
		haveCache = true;

	bool loadedFromCache = false;
	if (haveCache)
	{
		Buffer aDescBuffer;
		if (theSexyApp->ReadBufferFromFile(theFontDescFileName, &aDescBuffer, true))
		{
		    // TODO: Implement/Find PopCap Crypt library
			/*MD5Context aContext;
			unsigned char aHash[16];
			MD5Init(&aContext);
			MD5Update(&aContext, (unsigned char*) aDescBuffer.GetDataPtr(), aDescBuffer.GetDataLen());
			MD5Final(aHash, &aContext);

			// The first 16 bytes of the cache file are the MD5 of the .txt font description
			if (memcmp(aCacheBuffer.GetDataPtr(), aHash, 16) == 0)
			{
			    // TODO: aCacheBuffer.GetDataLen() - 16 might be wrong
				SerializeRead((void*) (aCacheBuffer.GetDataPtr() + 16), aCacheBuffer.GetDataLen() - 16);
				loadedFromCache = true;
			}*/
		}
	}

	if (!loadedFromCache)
	{
		mFontData->Load(theSexyApp, theFontDescFileName);
		mPointSize = mFontData->mDefaultPointSize;
		mActivateAllLayers = false;
		GenerateActiveFontLayers();
		mActiveListValid = true;
		mForceScaledImagesWhite = false;

		if (theSexyApp->mWriteFontCacheDir)
		{
			Buffer aDescBuffer;
			if (theSexyApp->ReadBufferFromFile(theFontDescFileName, &aDescBuffer, true))
			{
			    // TODO: Implement/Find PopCap Crypt library
				/*MD5Context aContext;
				unsigned char aHash[16];
				MD5Init(&aContext);
				MD5Update(&aContext, (unsigned char*) aDescBuffer.GetDataPtr(), aDescBuffer.GetDataLen());
				MD5Final(aHash, &aContext);

				MkDir(GetFileDir(aCachedFileName));

				int aSize = SerializeWrite(NULL, 0);           // query required size
				int aTotalSize = aSize + 16;
				unsigned char* aData = new unsigned char[aTotalSize];
				memcpy(aData, aHash, 16);
				SerializeWrite(aData + 16, aSize);
				theSexyApp->WriteBytesToFile(aCachedFileName, aData, aTotalSize);
				delete [] aData;*/
			}
		}
	}
}

ImageFont::ImageFont(Image *theFontImage) // for constructing your own image font without a file descriptor
{
	// TODO: Implement
    mFontData = nullptr;
}

ImageFont::ImageFont(const ImageFont& theImageFont) :
    Font(theImageFont),
    mScale(theImageFont.mScale),
    mFontData(theImageFont.mFontData),
    mPointSize(theImageFont.mPointSize),
    mTagVector(theImageFont.mTagVector),
    mActivateAllLayers(theImageFont.mActivateAllLayers),
    mActiveListValid(theImageFont.mActiveListValid),
    mActiveLayerList(theImageFont.mActiveLayerList),
    mWantAlphaCorrection(theImageFont.mWantAlphaCorrection),
    mForceScaledImagesWhite(theImageFont.mForceScaledImagesWhite)
{
    {
        AutoCrit aAutoCrit(gSexyAppBase->mCritSect);
        gSexyAppBase->mImageFontSet.insert(this);
    }

    mFontData->Ref();

    if (mActiveListValid)
        mActiveLayerList = theImageFont.mActiveLayerList;
}

ImageFont::ImageFont(Image* theFontImage, const std::string& theFontDescFileName)
{
    mScale = 1.0;
    mFontData = new FontData();
    mFontData->Ref();
    mFontData->LoadLegacy(theFontImage, theFontDescFileName);
    mPointSize = mFontData->mDefaultPointSize;
    mActivateAllLayers = false;
    GenerateActiveFontLayers();
    mActiveListValid = true;
}

ImageFont::~ImageFont()
{
	// TODO: Implement
}

void ImageFont::GenerateActiveFontLayers()
{
    // TODO: Implement
}

Font* ImageFont::Duplicate()
{
	return new ImageFont(*this);
}

bool ImageFont::AddTag(const std::string& theTagName)
{
    // TODO: Implement
    return false;
}

bool ImageFont::RemoveTag(const std::string& theTagName)
{
    // TODO: Implement
    return false;
}

bool ImageFont::HasTag(const std::string& theTagName)
{
    // TODO: Implement
    return false;
}

std::string ImageFont::GetDefine(const std::string& theName)
{
    // TODO: Implement
    return "";
}

void ImageFont::Prepare()
{
    // TODO: Implement
}

void ImageFont::PushLayerColor(const std::string &theLayerName, const Color &theColor)
{
    // TODO: Implement
}

void ImageFont::PopLayerColor(const std::string &theLayerName)
{
    // TODO: Implement
}

ImageFont* ImageFont::ReadFromCache(const std::string& aPath, const std::string &aVariant)
{
    // TODO: Implement
    return nullptr;
}

void ImageFont::WriteToCache(const std::string& aPath, const std::string &aVariant)
{
    // TODO: Implement
}
