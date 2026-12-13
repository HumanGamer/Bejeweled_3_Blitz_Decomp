#include "ImageFont.h"

#include "AutoCrit.h"
#include "DDImage.h"
#include "MemoryImage.h"

using namespace Sexy;

static ulong gWhiteAlphaPalette[256] =
{
	0x00FFFFFF, 0x01FFFFFF, 0x02FFFFFF, 0x03FFFFFF, 0x04FFFFFF, 0x05FFFFFF, 0x06FFFFFF, 0x07FFFFFF,
	0x08FFFFFF, 0x09FFFFFF, 0x0AFFFFFF, 0x0BFFFFFF, 0x0CFFFFFF, 0x0DFFFFFF, 0x0EFFFFFF, 0x0FFFFFFF,
	0x10FFFFFF, 0x11FFFFFF, 0x12FFFFFF, 0x13FFFFFF, 0x14FFFFFF, 0x15FFFFFF, 0x16FFFFFF, 0x17FFFFFF,
	0x18FFFFFF, 0x19FFFFFF, 0x1AFFFFFF, 0x1BFFFFFF, 0x1CFFFFFF, 0x1DFFFFFF, 0x1EFFFFFF, 0x1FFFFFFF,
	0x20FFFFFF, 0x21FFFFFF, 0x22FFFFFF, 0x23FFFFFF, 0x24FFFFFF, 0x25FFFFFF, 0x26FFFFFF, 0x27FFFFFF,
	0x28FFFFFF, 0x29FFFFFF, 0x2AFFFFFF, 0x2BFFFFFF, 0x2CFFFFFF, 0x2DFFFFFF, 0x2EFFFFFF, 0x2FFFFFFF,
	0x30FFFFFF, 0x31FFFFFF, 0x32FFFFFF, 0x33FFFFFF, 0x34FFFFFF, 0x35FFFFFF, 0x36FFFFFF, 0x37FFFFFF,
	0x38FFFFFF, 0x39FFFFFF, 0x3AFFFFFF, 0x3BFFFFFF, 0x3CFFFFFF, 0x3DFFFFFF, 0x3EFFFFFF, 0x3FFFFFFF,
	0x40FFFFFF, 0x41FFFFFF, 0x42FFFFFF, 0x43FFFFFF, 0x44FFFFFF, 0x45FFFFFF, 0x46FFFFFF, 0x47FFFFFF,
	0x48FFFFFF, 0x49FFFFFF, 0x4AFFFFFF, 0x4BFFFFFF, 0x4CFFFFFF, 0x4DFFFFFF, 0x4EFFFFFF, 0x4FFFFFFF,
	0x50FFFFFF, 0x51FFFFFF, 0x52FFFFFF, 0x53FFFFFF, 0x54FFFFFF, 0x55FFFFFF, 0x56FFFFFF, 0x57FFFFFF,
	0x58FFFFFF, 0x59FFFFFF, 0x5AFFFFFF, 0x5BFFFFFF, 0x5CFFFFFF, 0x5DFFFFFF, 0x5EFFFFFF, 0x5FFFFFFF,
	0x60FFFFFF, 0x61FFFFFF, 0x62FFFFFF, 0x63FFFFFF, 0x64FFFFFF, 0x65FFFFFF, 0x66FFFFFF, 0x67FFFFFF,
	0x68FFFFFF, 0x69FFFFFF, 0x6AFFFFFF, 0x6BFFFFFF, 0x6CFFFFFF, 0x6DFFFFFF, 0x6EFFFFFF, 0x6FFFFFFF,
	0x70FFFFFF, 0x71FFFFFF, 0x72FFFFFF, 0x73FFFFFF, 0x74FFFFFF, 0x75FFFFFF, 0x76FFFFFF, 0x77FFFFFF,
	0x78FFFFFF, 0x79FFFFFF, 0x7AFFFFFF, 0x7BFFFFFF, 0x7CFFFFFF, 0x7DFFFFFF, 0x7EFFFFFF, 0x7FFFFFFF,
	0x80FFFFFF, 0x81FFFFFF, 0x82FFFFFF, 0x83FFFFFF, 0x84FFFFFF, 0x85FFFFFF, 0x86FFFFFF, 0x87FFFFFF,
	0x88FFFFFF, 0x89FFFFFF, 0x8AFFFFFF, 0x8BFFFFFF, 0x8CFFFFFF, 0x8DFFFFFF, 0x8EFFFFFF, 0x8FFFFFFF,
	0x90FFFFFF, 0x91FFFFFF, 0x92FFFFFF, 0x93FFFFFF, 0x94FFFFFF, 0x95FFFFFF, 0x96FFFFFF, 0x97FFFFFF,
	0x98FFFFFF, 0x99FFFFFF, 0x9AFFFFFF, 0x9BFFFFFF, 0x9CFFFFFF, 0x9DFFFFFF, 0x9EFFFFFF, 0x9FFFFFFF,
	0xA0FFFFFF, 0xA1FFFFFF, 0xA2FFFFFF, 0xA3FFFFFF, 0xA4FFFFFF, 0xA5FFFFFF, 0xA6FFFFFF, 0xA7FFFFFF,
	0xA8FFFFFF, 0xA9FFFFFF, 0xAAFFFFFF, 0xABFFFFFF, 0xACFFFFFF, 0xADFFFFFF, 0xAEFFFFFF, 0xAFFFFFFF,
	0xB0FFFFFF, 0xB1FFFFFF, 0xB2FFFFFF, 0xB3FFFFFF, 0xB4FFFFFF, 0xB5FFFFFF, 0xB6FFFFFF, 0xB7FFFFFF,
	0xB8FFFFFF, 0xB9FFFFFF, 0xBAFFFFFF, 0xBBFFFFFF, 0xBCFFFFFF, 0xBDFFFFFF, 0xBEFFFFFF, 0xBFFFFFFF,
	0xC0FFFFFF, 0xC1FFFFFF, 0xC2FFFFFF, 0xC3FFFFFF, 0xC4FFFFFF, 0xC5FFFFFF, 0xC6FFFFFF, 0xC7FFFFFF,
	0xC8FFFFFF, 0xC9FFFFFF, 0xCAFFFFFF, 0xCBFFFFFF, 0xCCFFFFFF, 0xCDFFFFFF, 0xCEFFFFFF, 0xCFFFFFFF,
	0xD0FFFFFF, 0xD1FFFFFF, 0xD2FFFFFF, 0xD3FFFFFF, 0xD4FFFFFF, 0xD5FFFFFF, 0xD6FFFFFF, 0xD7FFFFFF,
	0xD8FFFFFF, 0xD9FFFFFF, 0xDAFFFFFF, 0xDBFFFFFF, 0xDCFFFFFF, 0xDDFFFFFF, 0xDEFFFFFF, 0xDFFFFFFF,
	0xE0FFFFFF, 0xE1FFFFFF, 0xE2FFFFFF, 0xE3FFFFFF, 0xE4FFFFFF, 0xE5FFFFFF, 0xE6FFFFFF, 0xE7FFFFFF,
	0xE8FFFFFF, 0xE9FFFFFF, 0xEAFFFFFF, 0xEBFFFFFF, 0xECFFFFFF, 0xEDFFFFFF, 0xEEFFFFFF, 0xEFFFFFFF,
	0xF0FFFFFF, 0xF1FFFFFF, 0xF2FFFFFF, 0xF3FFFFFF, 0xF4FFFFFF, 0xF5FFFFFF, 0xF6FFFFFF, 0xF7FFFFFF,
	0xF8FFFFFF, 0xF9FFFFFF, 0xFAFFFFFF, 0xFBFFFFFF, 0xFCFFFFFF, 0xFDFFFFFF, 0xFEFFFFFF, 0xFFFFFFFF
};

CharData::CharData()
{
    mImageRect = Rect(0, 0, 0, 0);
    mOffset = Point(0, 0);
    mKerningFirst = 0;
    mKerningCount = 0;
    mWidth = 0;
    mOrder = 0;
}

int CharDataHashTable::GetBucketIndex(wchar_t theChar)
{
    uint aHash = (uint)theChar;
    if (!mOrderedHash)
    {
        const uint m = 0x5BD1E995;
        aHash ^= 0xBEEFCAFE;
        aHash *= m;
        aHash ^= aHash >> 13;
        aHash *= m;
        aHash ^= aHash >> 15;
    }
    return aHash & (HASH_BUCKET_COUNT - 1);
}

CharDataHashTable::CharDataHashTable()
{
    mOrderedHash = false;
    mHashEntries.resize(HASH_BUCKET_COUNT);
}

CharDataHashTable::CharDataHashTable(const CharDataHashTable& theHashTable) :
    mOrderedHash(theHashTable.mOrderedHash),
    mCharData(theHashTable.mCharData),
    mHashEntries(theHashTable.mHashEntries)
{
}

CharDataHashTable::~CharDataHashTable() = default;

CharData *CharDataHashTable::GetCharData(wchar_t theChar, bool theAllowAdd)
{
    uint anEntryIndex = GetBucketIndex(theChar);
    CharDataHashEntry* anEntry = &mHashEntries[anEntryIndex];

    if (anEntry->mChar == theChar)
        return &mCharData[anEntry->mDataIndex];

    if (anEntry->mChar == 0)
    {
        if (!theAllowAdd) // TODO: This is a guess because theAllowAdd was constant folded. Try to verify with other builds.
            return nullptr;

        // Empty bucket: claim it
        anEntry->mChar = theChar;
        anEntry->mDataIndex = (ushort)mCharData.size();
        mCharData.push_back(CharData());
        CharData* aCharData = &mCharData[anEntry->mDataIndex];
        aCharData->mHashEntryIndex = anEntryIndex;
        return aCharData;
    }

    // Walk the collision chain
    for (;;)
    {
        if (anEntry->mChar == theChar)
            return &mCharData[anEntry->mDataIndex];
        if (anEntry->mNext == (uint)-1)
            break;
        anEntryIndex = anEntry->mNext;
        anEntry = &mHashEntries[anEntryIndex];
    }

    if (!theAllowAdd) // TODO: This is a guess because theAllowAdd was constant folded. Try to verify with other builds.
        return nullptr;

    // Not found: append a new chained entry
    anEntry->mNext = mHashEntries.size();
    mHashEntries.push_back(CharDataHashEntry());

    CharDataHashEntry* aPrevEntry = &mHashEntries[anEntryIndex];
    CharDataHashEntry* aNewEntry = &mHashEntries[aPrevEntry->mNext];
    aNewEntry->mChar = theChar;
    aNewEntry->mDataIndex = (ushort)mCharData.size();
    mCharData.push_back(CharData());
    CharData* aCharData = &mCharData[aNewEntry->mDataIndex];
    aCharData->mHashEntryIndex = aPrevEntry->mNext;
    return aCharData;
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
    DataElementMap::iterator anItr = mDefineMap.begin();
    while (anItr != mDefineMap.end())
    {
        std::wstring aDefineName = anItr->first;
        DataElement* aDataElement = anItr->second;

        delete aDataElement;
        ++anItr;
    }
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
    if (theElement->mIsList)
    {
        DoubleVector aFactorVector;
        if (!DataToDoubleVector(theElement, &aFactorVector) && (aFactorVector.size() == 4))
            return false;

        theColor = Color(
            (int)(aFactorVector[0] * 255),
            (int)(aFactorVector[1] * 255),
            (int)(aFactorVector[2] * 255),
            (int)(aFactorVector[3] * 255));

        return true;
    }

    int aColor = 0;
    if (!StringToInt(((SingleDataElement*)theElement)->mString, &aColor))
        return false;

    theColor = aColor;
    return true;
}

bool FontData::DataToLayer(DataElement* theSource, FontLayer** theFontLayer)
{
    *theFontLayer = nullptr;

    if (theSource->mIsList)
        return false;

    std::string aLayerName = WStringToString(StringToUpper(((SingleDataElement*)theSource)->mString));

    FontLayerMap::iterator anItr = mFontLayerMap.find(aLayerName);
    if (anItr == mFontLayerMap.end())
    {
        Error(_S("Undefined Layer"));
        return false;
    }

    *theFontLayer = anItr->second;
    return true;
}

bool FontData::HandleCommand(const ListDataElement& theParams)
{
    std::wstring aCmd = ((SingleDataElement*)theParams.mElementVector[0])->mString;

	bool invalidNumParams = false;
	bool invalidParamFormat = false;
	bool literalError = false;
	bool sizeMismatch = false;

	if (_wcsicmp(aCmd.c_str(), _S("Define")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			if (!theParams.mElementVector[1]->mIsList)
			{
				std::wstring aDefineName = StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString);

				if (!IsImmediate(aDefineName))
				{
					DataElementMap::iterator anItr = mDefineMap.find(aDefineName);
					if (anItr != mDefineMap.end())
					{
						delete anItr->second;
						mDefineMap.erase(anItr);
					}

					if (theParams.mElementVector[2]->mIsList)
					{
						ListDataElement* aValues = new ListDataElement();
						if (!GetValues(((ListDataElement*)theParams.mElementVector[2]), aValues))
						{
							delete aValues;
							return false;
						}

						mDefineMap.insert(DataElementMap::value_type(aDefineName, aValues));
					}
					else
					{
						SingleDataElement* aDefParam = (SingleDataElement*)theParams.mElementVector[2];

						DataElement* aDerefVal = Dereference(aDefParam->mString);

						if (aDerefVal)
							mDefineMap.insert(DataElementMap::value_type(aDefineName, aDerefVal->Duplicate()));
						else
							mDefineMap.insert(DataElementMap::value_type(aDefineName, aDefParam->Duplicate()));
					}
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("CreateHorzSpanRectList")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			IntVector aRectIntVector;
			IntVector aWidthsVector;

			if ((!theParams.mElementVector[1]->mIsList) &&
				(DataToIntVector(theParams.mElementVector[2], &aRectIntVector)) &&
				(aRectIntVector.size() == 4) &&
				(DataToIntVector(theParams.mElementVector[3], &aWidthsVector)))
			{
				std::wstring aDefineName = StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString);

				int aXPos = 0;

				ListDataElement* aRectList = new ListDataElement();

				for (ulong aWidthNum = 0; aWidthNum < aWidthsVector.size(); aWidthNum++)
				{
					ListDataElement* aRectElement = new ListDataElement();
					aRectList->mElementVector.push_back(aRectElement);

					std::wstring aStr;

					aStr = StrFormat(_S("%d"), aRectIntVector[0] + aXPos);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aStr = StrFormat(_S("%d"), aRectIntVector[1]);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aStr = StrFormat(_S("%d"), aWidthsVector[aWidthNum]);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aStr = StrFormat(_S("%d"), aRectIntVector[3]);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aXPos += aWidthsVector[aWidthNum];
				}

				DataElementMap::iterator anItr = mDefineMap.find(aDefineName);
				if (anItr != mDefineMap.end())
				{
					delete anItr->second;
					mDefineMap.erase(anItr);
				}

				mDefineMap.insert(DataElementMap::value_type(aDefineName, aRectList));
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("SetDefaultPointSize")) == 0)
	{
		if (theParams.mElementVector.size() == 2)
		{
			int aPointSize;

			if ((!theParams.mElementVector[1]->mIsList) &&
				(StringToInt(((SingleDataElement*)theParams.mElementVector[1])->mString, &aPointSize)))
			{
				mDefaultPointSize = aPointSize;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("SetCharMap")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			WideStringVector aFromVector;
			WideStringVector aToVector;

			if ((DataToStringVector(theParams.mElementVector[1], &aFromVector)) &&
				(DataToStringVector(theParams.mElementVector[2], &aToVector)))
			{
				if (aFromVector.size() == aToVector.size())
				{
					for (ulong aMapIdx = 0; aMapIdx < aFromVector.size(); aMapIdx++)
					{
						if ((aFromVector[aMapIdx].length() == 1) && (aToVector[aMapIdx].length() == 1))
						{
							mCharMap.insert(std::map<wchar_t, wchar_t>::value_type(aFromVector[aMapIdx][0], aToVector[aMapIdx][0]));
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("CreateLayer")) == 0)
	{
		if (theParams.mElementVector.size() == 2)
		{
			if (!theParams.mElementVector[1]->mIsList)
			{
				std::string aLayerName = WStringToString(StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString));

				mFontLayerList.push_back(FontLayer(this));
				FontLayer* aFontLayer = &mFontLayerList.back();
				aFontLayer->mLayerName = aLayerName;
				aFontLayer->mBaseOrder = (int)mFontLayerList.size() - 1;

				if (!mFontLayerMap.insert(FontLayerMap::value_type(aLayerName, aFontLayer)).second)
				{
					Error(_S("Layer Already Exists"));
				}
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("CreateLayerFrom")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aSourceLayer;

			if ((!theParams.mElementVector[1]->mIsList) && (DataToLayer(theParams.mElementVector[2], &aSourceLayer)))
			{
				std::string aLayerName = WStringToString(StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString));

				mFontLayerList.push_back(FontLayer(*aSourceLayer));
				FontLayer* aFontLayer = &mFontLayerList.back();
				aFontLayer->mLayerName = aLayerName;
				aFontLayer->mBaseOrder = (int)mFontLayerList.size() - 1;

				if (!mFontLayerMap.insert(FontLayerMap::value_type(aLayerName, aFontLayer)).second)
				{
					Error(_S("Layer Already Exists"));
				}
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerRequireTags")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			WideStringVector aStringVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aStringVector)))
			{
				for (ulong i = 0; i < aStringVector.size(); i++)
					aLayer->mRequiredTags.push_back(WStringToString(StringToUpper(aStringVector[i])));
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerExcludeTags")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			WideStringVector aStringVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aStringVector)))
			{
				for (ulong i = 0; i < aStringVector.size(); i++)
					aLayer->mExcludedTags.push_back(WStringToString(StringToUpper(aStringVector[i])));
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerPointRange")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList) &&
				(!theParams.mElementVector[3]->mIsList))
			{
				int aMinPointSize;
				int aMaxPointSize;

				if ((StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aMinPointSize)) &&
					(StringToInt(((SingleDataElement*)theParams.mElementVector[3])->mString, &aMaxPointSize)))
				{
					aLayer->mMinPointSize = aMinPointSize;
					aLayer->mMaxPointSize = aMaxPointSize;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetPointSize")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aPointSize;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aPointSize))
				{
					aLayer->mPointSize = aPointSize;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetHeight")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aHeight;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aHeight))
				{
					aLayer->mHeight = aHeight;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetImage")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			std::wstring aFileNameString;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToString(theParams.mElementVector[2], &aFileNameString)))
			{
				std::string aFileName = GetPathFrom(ToString(aFileNameString), GetFileDir(mSourceFile));

				bool aWriteToSexyCache = gSexyAppBase->mWriteToSexyCache;
				gSexyAppBase->mWriteToSexyCache = false;

				bool isNew;
				SharedImageRef anImage = mApp->GetSharedImage(aFileName, "", &isNew, false);

				aLayer->mImageFileName = aFileName;
				gSexyAppBase->mWriteToSexyCache = aWriteToSexyCache;

				if ((Image*)anImage != NULL)
				{
					if (isNew)
					{
						// Is the image pure white (or fully clear)? Then keep only the alpha channel.
						aLayer->mImageIsWhite = true;

						int aNumPixels = anImage->mWidth * anImage->mHeight;
						ulong* aBits = anImage->GetBits();
						for (int i = 0; i < aNumPixels; i++)
						{
							if (((aBits[i] & 0xFFFFFF) != 0xFFFFFF) && (aBits[i] != 0))
							{
								aLayer->mImageIsWhite = false;
								break;
							}
						}

						if (aLayer->mImageIsWhite)
						{
							anImage->mColorTable = new ulong[256];
							anImage->mColorIndices = new uchar[aNumPixels];
							for (int i = 0; i < aNumPixels; i++)
								anImage->mColorIndices[i] = (uchar)(aBits[i] >> 24);
							memcpy(anImage->mColorTable, gWhiteAlphaPalette, 256 * sizeof(ulong));

							delete[] anImage->mBits;
							anImage->mBits = NULL;
						}
						else
							anImage->Palletize();

						((DDImage*)anImage)->WriteToCache(GetFullPath(aFileName), "GetImage");
					}
					else if (anImage->mColorTable != NULL)
					{
						aLayer->mImageIsWhite = true;
						for (int i = 0; i < 256; i++)
						{
							if (((anImage->mColorTable[i] & 0xFFFFFF) != 0xFFFFFF) && (anImage->mColorTable[i] != 0))
							{
								aLayer->mImageIsWhite = false;
								break;
							}
						}
					}

					aLayer->mImage = anImage;
				}
				else
				{
					Error(_S("Failed to Load Image"));
					return false;
				}
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetDrawMode")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) && (!theParams.mElementVector[2]->mIsList))
			{
				int anDrawMode;
				if ((StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anDrawMode)) &&
					(anDrawMode >= 0) && (anDrawMode <= 1))
				{
					aLayer->mDrawMode = anDrawMode;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetColorMult")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if (DataToLayer(theParams.mElementVector[1], &aLayer))
			{
				if (!GetColorFromDataElement(theParams.mElementVector[2], aLayer->mColorMult))
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetColorAdd")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if (DataToLayer(theParams.mElementVector[1], &aLayer))
			{
				if (!GetColorFromDataElement(theParams.mElementVector[2], aLayer->mColorAdd))
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetAscent")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int anAscent;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anAscent))
				{
					aLayer->mAscent = anAscent;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetAscentPadding")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int anAscent;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anAscent))
				{
					aLayer->mAscentPadding = anAscent;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetLineSpacingOffset")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int anAscent;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anAscent))
				{
					aLayer->mLineSpacingOffset = anAscent;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetOffset")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			IntVector anOffset;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) && (DataToIntVector(theParams.mElementVector[2], &anOffset)) && (anOffset.size() == 2))
			{
				aLayer->mOffset.mX = anOffset[0];
				aLayer->mOffset.mY = anOffset[1];
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetCharWidths")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			WideStringVector aCharsVector;
			IntVector aCharWidthsVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToIntVector(theParams.mElementVector[3], &aCharWidthsVector)))
			{
				if (aCharsVector.size() == aCharWidthsVector.size())
				{
					for (ulong i = 0; i < aCharsVector.size(); i++)
					{
						if (aCharsVector[i].length() == 1)
						{
							aLayer->GetCharData(aCharsVector[i][0])->mWidth = aCharWidthsVector[i];
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetSpacing")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			IntVector anOffset;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aSpacing;

				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aSpacing))
				{
					aLayer->mSpacing = aSpacing;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetImageMap")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			WideStringVector aCharsVector;
			ListDataElement aRectList;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToList(theParams.mElementVector[3], &aRectList)))
			{
				if (aCharsVector.size() == aRectList.mElementVector.size())
				{
					if ((Image*)aLayer->mImage != NULL)
					{
						int anImageWidth = aLayer->mImage->GetWidth();
						int anImageHeight = aLayer->mImage->GetHeight();

						for (ulong i = 0; i < aCharsVector.size(); i++)
						{
							IntVector aRectElement;

							if ((aCharsVector[i].length() == 1) &&
								(DataToIntVector(aRectList.mElementVector[i], &aRectElement)) &&
								(aRectElement.size() == 4))
							{
								Rect aRect = Rect(aRectElement[0], aRectElement[1], aRectElement[2], aRectElement[3]);

								if ((aRect.mWidth > 0) &&
									((aRect.mX < 0) || (aRect.mY < 0) ||
									(aRect.mX + aRect.mWidth > anImageWidth) || (aRect.mY + aRect.mHeight > anImageHeight)))
								{
									Error(_S("Image rectangle out of bounds"));
									return false;
								}

								aLayer->GetCharData(aCharsVector[i][0])->mImageRect = aRect;
							}
							else
								invalidParamFormat = true;
						}

						aLayer->mDefaultHeight = 0;
						int aCharDataCount = (int)aLayer->mCharDataHashTable.mCharData.size();
						CharData* aCharData = &aLayer->mCharDataHashTable.mCharData.front();
						for (int aCharNum = 0; aCharNum < aCharDataCount; aCharNum++, aCharData++)
						{
							if (aCharData->mImageRect.mHeight + aCharData->mOffset.mY > aLayer->mDefaultHeight)
								aLayer->mDefaultHeight = aCharData->mImageRect.mHeight + aCharData->mOffset.mY;
						}
					}
					else
					{
						Error(_S("Layer image not set"));
						return false;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetCharOffsets")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			WideStringVector aCharsVector;
			ListDataElement aRectList;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToList(theParams.mElementVector[3], &aRectList)))
			{
				if (aCharsVector.size() == aRectList.mElementVector.size())
				{
					for (ulong i = 0; i < aCharsVector.size(); i++)
					{
						IntVector aRectElement;

						if ((aCharsVector[i].length() == 1) &&
							(DataToIntVector(aRectList.mElementVector[i], &aRectElement)) &&
							(aRectElement.size() == 2))
						{
							aLayer->GetCharData(aCharsVector[i][0])->mOffset = Point(aRectElement[0], aRectElement[1]);
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetKerningPairs")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			WideStringVector aPairsVector;
			IntVector anOffsetsVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aPairsVector)) &&
				(DataToIntVector(theParams.mElementVector[3], &anOffsetsVector)))
			{
				if (aPairsVector.size() == anOffsetsVector.size())
				{
					struct SortedKern
					{
						wchar_t mKey;
						wchar_t mValue;
						int mOffset;

						SortedKern(wchar_t inKey, wchar_t inValue, int inOffset) : mKey(inKey), mValue(inValue), mOffset(inOffset) {}

						static int Compare(const void* a, const void* b)
						{
							const SortedKern* aKern = (const SortedKern*)a;
							const SortedKern* bKern = (const SortedKern*)b;
							if (aKern->mKey < bKern->mKey)
								return -1;
							if (aKern->mKey > bKern->mKey)
								return 1;
							if (aKern->mValue < bKern->mValue)
								return -1;
							if (aKern->mValue > bKern->mValue)
								return 1;
							return 0;
						}
					};

					std::vector<SortedKern> aSortedKernList;

					for (ulong i = 0; i < aPairsVector.size(); i++)
					{
						if (aPairsVector[i].length() == 2)
						{
							aLayer->GetCharData(aPairsVector[i][0]);
							aSortedKernList.push_back(SortedKern(aPairsVector[i][0], aPairsVector[i][1], anOffsetsVector[i]));
						}
						else
							invalidParamFormat = true;
					}

					if (aSortedKernList.size() > 0)
						qsort(&aSortedKernList[0], aSortedKernList.size(), sizeof(SortedKern), SortedKern::Compare);

					aLayer->mKerningData.resize(aSortedKernList.size());
					for (ulong i = 0; i < aSortedKernList.size(); i++)
					{
						SortedKern& aKern = aSortedKernList[i];

						ushort* aKernData = (ushort*)&aLayer->mKerningData[i];
						aKernData[0] = aKern.mValue;
						aKernData[1] = (ushort)aKern.mOffset;

						CharData* aCharData = aLayer->GetCharData(aKern.mKey);
						if (aCharData->mKerningCount == 0)
							aCharData->mKerningFirst = (ushort)i;
						aCharData->mKerningCount++;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetBaseOrder")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aBaseOrder;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aBaseOrder))
				{
					aLayer->mBaseOrder = aBaseOrder;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetCharOrders")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			WideStringVector aCharsVector;
			IntVector aCharOrdersVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToIntVector(theParams.mElementVector[3], &aCharOrdersVector)))
			{
				if (aCharsVector.size() == aCharOrdersVector.size())
				{
					for (ulong i = 0; i < aCharsVector.size(); i++)
					{
						if (aCharsVector[i].length() == 1)
						{
							aLayer->GetCharData(aCharsVector[i][0])->mOrder = aCharOrdersVector[i];
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetExInfo")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			WideStringVector aKeys;
			WideStringVector aValues;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aKeys)) &&
				(DataToStringVector(theParams.mElementVector[3], &aValues)))
			{
				if (aKeys.size() == aValues.size())
				{
					for (ulong i = 0; i < aKeys.size(); i++)
						aLayer->mExtendedInfo.insert(std::map<std::wstring, std::wstring>::value_type(aKeys[i], aValues[i]));
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (_wcsicmp(aCmd.c_str(), _S("LayerSetAlphaCorrection")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			int aUseAlphaCorrection = 0;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToInt(theParams.mElementVector[2], &aUseAlphaCorrection)))
			{
				aLayer->mUseAlphaCorrection = aUseAlphaCorrection != 0;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else
	{
		Error(_S("Unknown Command"));
		return false;
	}

	if (invalidNumParams)
	{
		Error(_S("Invalid Number of Parameters"));
		return false;
	}

	if (invalidParamFormat)
	{
		Error(_S("Invalid Paramater Type"));
		return false;
	}

	if (literalError)
	{
		Error(_S("Undefined Value"));
		return false;
	}

	if (sizeMismatch)
	{
		Error(_S("List Size Mismatch"));
		return false;
	}

	return true;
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
