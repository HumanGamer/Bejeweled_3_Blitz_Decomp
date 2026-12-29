#include "PopAnim.h"

#include "AutoCrit.h"
#include "Graphics.h"
#include "MemoryImage.h"
#include "SexyAppBase.h"

using namespace Sexy;

PopAnimModParser::PopAnimModParser()
{
    // TODO: Implement
}

bool PopAnimModParser::Error(const std::string &theError)
{
    // TODO: Implement
    return false;
}

void PopAnimModParser::SetParamHelper(PASpriteDef *theSpriteDef, const std::string &theParam, int *unk1, const std::string &unk2)
{
    // TODO: Implement
}

bool PopAnimModParser::HandleCommand(const ListDataElement &theParams)
{
    // TODO: Implement
    return false;
}

PopAnim::PopAnim(int theId, PopAnimListener *theListener)
{
    {
        AutoCrit anAutoCrit(gSexyAppBase->mCritSect);
        gSexyAppBase->mPopAnimSet.insert(this);
    }

    mId = theId;
    mListener = theListener;
    mMirror = false;
    mAdditive = false;
    mColor = Color::White;
    mAnimRate = 0;
    mLoaded = false;
    mAnimRunning = false;
    mMainSpriteInst = nullptr;
    mMainAnimDef = nullptr;
    mInterpolate = true;
    mLoadedImageIsNew = false;
    mRandUsed = false;
    Clear();
    mImgScale = 1.0;
    mDrawScale = 1.0;
    mVersion = 0;
    mPaused = false;
    mColorizeType = false;
    mTransDirty = true;

    mImageSearchPathVector.push_back("");
    mImageSearchPathVector.push_back("images\\");
}

PopAnim::PopAnim(const PopAnim &thePopAnim)
{
    {
        AutoCrit anAutoCrit(gSexyAppBase->mCritSect);
        gSexyAppBase->mPopAnimSet.insert(this);
    }

    *this = thePopAnim;

    mMainSpriteInst = new PASpriteInst();
    mMainSpriteInst->mDef = nullptr;
    mMainSpriteInst->mParent = nullptr;

    mMainAnimDef->mRefCount++;
}

bool PopAnim::Fail(const std::string &theError)
{
    mError = theError;
    return false;
}

void PopAnim::Clear()
{
    mMirror = false;
    mColor = Color::White;
    mLoaded = false;
    mRandUsed = false;
    mAnimRunning = false;
    mAnimRate = 0;
    mError.clear();

    mImageVector.clear();
    mModPamFile.clear();
    mRemapList.clear();
    mCRCBuffer.Clear();

    if (mMainAnimDef != nullptr)
    {
        if (mMainAnimDef->mRefCount == 0)
        {
            mMainAnimDef->mSpriteDefVector.clear();
            delete mMainAnimDef;
        }
        else
            mMainAnimDef->mRefCount--;
    }
    mMainAnimDef = nullptr;
    mTransDirty = true;

    delete mMainSpriteInst;
    mMainSpriteInst = nullptr;
}

static const std::string& WildcardExpand(const std::string& theValue, int theMatchStart,
                                         int theMatchEnd, const std::string& theReplacement)
{
    static std::string aResult;

    if (theReplacement.length() == 0)
    {
        aResult.clear();
    }
    else if (theReplacement[0] == '*')
    {
        if (theReplacement.length() == 1)                                    // "*"
        {
            aResult = theValue.substr(0, theMatchStart) + theValue.substr(theMatchEnd);
        }
        else if (theReplacement[theReplacement.length() - 1] == '*')         // "*abc*"
        {
            aResult = theValue.substr(0, theMatchStart)
                    + theReplacement.substr(1, theReplacement.length() - 2)
                    + theValue.substr(theMatchEnd);
        }
        else                                                                 // "*abc"
        {
            aResult = theValue.substr(0, theMatchStart)
                    + theReplacement.substr(1, theReplacement.length() - 1);
        }
    }
    else if (theReplacement[theReplacement.length() - 1] == '*')             // "abc*"
    {
        aResult = theReplacement.substr(0, theReplacement.length() - 1)
                + theValue.substr(theMatchEnd);
    }
    else                                                                     // "abc"
    {
        aResult = theReplacement;
    }

    return aResult;
}

static bool WildcardReplace(const std::string& theValue, const std::string& theWildcard,
                            const std::string& theReplacement, std::string& theResult)
{
    static std::string aUnused;     // 0xBD2008: constructed here, never read

    if (theWildcard.empty())
        return false;

    if (theWildcard[0] == '*')
    {
        if (theWildcard.length() == 1)          // "*"
        {
            theResult = WildcardExpand(theValue, 0, theValue.length(), theReplacement);
            return true;
        }

        if (theWildcard[theWildcard.length() - 1] == '*')      // "*abc*"
        {
            int aMatchLen = theWildcard.length() - 2;
            int aLastStart = theValue.length() - aMatchLen;

            for (int aStart = 0; aStart <= aLastStart; aStart++)
            {
                int i;
                for (i = 0; i < aMatchLen; i++)
                {
                    if (toupper((uchar)theWildcard[i + 1]) != toupper((uchar)theValue[aStart + i]))
                        break;
                }

                if (i >= aMatchLen)
                {
                    theResult = WildcardExpand(theValue, aStart, aStart + aMatchLen, theReplacement);
                    return true;
                }
            }
        }
        else                                                   // "*abc"
        {
            if (theValue.length() >= theWildcard.length() - 1 &&
                _stricmp(theWildcard.c_str() + 1,
                         theValue.c_str() + theValue.length() - theWildcard.length() + 1) == 0)
            {
                theResult = WildcardExpand(theValue, theValue.length() - theWildcard.length() + 1,
                                           theValue.length(), theReplacement);
                return true;
            }
        }

        return false;
    }

    if (theWildcard[theWildcard.length() - 1] == '*')          // "abc*"
    {
        if (theValue.length() >= theWildcard.length() - 1 &&
            _strnicmp(theWildcard.c_str(), theValue.c_str(), theWildcard.length() - 1) == 0)
        {
            theResult = WildcardExpand(theValue, 0, theWildcard.length() - 1, theReplacement);
            return true;
        }

        return false;
    }

    if (_stricmp(theWildcard.c_str(), theValue.c_str()) == 0)  // exact match
    {
        if (!theReplacement.empty())
        {
            if (theReplacement[0] == '*')
            {
                theResult = theValue + theReplacement.substr(1);
                return true;
            }

            if (theReplacement[theReplacement.length() - 1] == '*')
            {
                theResult = theReplacement.substr(0, theReplacement.length() - 1) + theValue;
                return true;
            }
        }

        theResult = theReplacement;
        return true;
    }

    return false;
}

const std::string &PopAnim::Remap(const std::string &theString)
{
    static std::string aResult;

    for (StringPairList::iterator anItr = mRemapList.begin();
         anItr != mRemapList.end(); ++anItr)
    {
        if (WildcardReplace(theString, anItr->first, anItr->second, aResult))
            return aResult;
    }

    return theString;
}

bool PopAnim::LoadFile(const std::string &theFileName, bool doMirror)
{
    Load_Init();
    mMirror = doMirror; // TODO: Verify, Inferred (constant folded)

    std::string anExt;
    int aDotPos = theFileName.rfind('.');
    if (aDotPos != std::string::npos)
        anExt = Lower(theFileName.substr(aDotPos));

    if (anExt == ".pam")
        return Load_LoadPam(theFileName);

    if (anExt == ".txt")
    {
        if (Load_LoadMod(theFileName))
            return true;
        if (mError.empty())
            mError = "Mod file loading error";
    }
    else if (anExt.empty())
    {
        if (Load_LoadPam(theFileName + ".pam"))
            return true;
        if (Load_LoadMod(theFileName + ".txt"))
            return true;
    }

    return false;
}

bool PopAnim::LoadSpriteDef(Buffer *theBuffer, PASpriteDef *theSpriteDef)
{
    std::map<int, PAObjectPos> aCurObjectMap;

    if (mVersion >= 4)
    {
        mMainAnimDef->mObjectNamePool.push_back(theBuffer->ReadString());
        theSpriteDef->mName = mMainAnimDef->mObjectNamePool.back().c_str();
        theSpriteDef->mAnimRate = theBuffer->ReadLong() / 65536.0;
        mCRCBuffer.WriteString(theSpriteDef->mName);
    }
    else
    {
        theSpriteDef->mName = nullptr;
        theSpriteDef->mAnimRate = mAnimRate;
    }

    int aNumFrames = theBuffer->ReadShort();
    if (mVersion >= 5)
    {
        theSpriteDef->mWorkAreaStart = theBuffer->ReadShort();
        theSpriteDef->mWorkAreaDuration = theBuffer->ReadShort();
    }
    else
    {
        theSpriteDef->mWorkAreaStart = 0;
        theSpriteDef->mWorkAreaDuration = aNumFrames - 1;
    }
    theSpriteDef->mWorkAreaDuration =
        min(theSpriteDef->mWorkAreaStart + theSpriteDef->mWorkAreaDuration, aNumFrames - 1)
        - theSpriteDef->mWorkAreaStart;

    mCRCBuffer.WriteShort(aNumFrames);
    theSpriteDef->mFrames.resize(aNumFrames);

    for (int aFrameNum = 0; aFrameNum < aNumFrames; aFrameNum++)
    {
        PAFrame* aFrame = &theSpriteDef->mFrames[aFrameNum];
        uchar aFrameFlags = theBuffer->ReadByte();

        if (aFrameFlags & 0x01)            // removes
        {
            int aNumRemoves = theBuffer->ReadByte();
            if (aNumRemoves == 255)
                aNumRemoves = theBuffer->ReadShort();

            for (int i = 0; i < aNumRemoves; i++)
            {
                int anObjectId = theBuffer->ReadShort();
                if (anObjectId >= 2047)
                    anObjectId = theBuffer->ReadLong();
                aCurObjectMap.erase(aCurObjectMap.find(anObjectId));
            }
        }

        if (aFrameFlags & 0x02)            // adds
        {
            int aNumAdds = theBuffer->ReadByte();
            if (aNumAdds == 255)
                aNumAdds = theBuffer->ReadShort();

            for (int i = 0; i < aNumAdds; i++)
            {
                PAObjectPos aPos;
                ushort aNumAndFlags = theBuffer->ReadShort();

                aPos.mObjectNum = aNumAndFlags & 0x7FF;
                if (aPos.mObjectNum == 2047)
                    aPos.mObjectNum = theBuffer->ReadLong();

                aPos.mIsSprite     = (aNumAndFlags & 0x8000) != 0;
                aPos.mIsAdditive   = (aNumAndFlags & 0x4000) != 0;
                aPos.mResNum       = theBuffer->ReadByte();
                aPos.mTimeScale    = 1.0f;
                aPos.mColor        = Color::White;
                aPos.mHasSrcRect   = false;
                aPos.mAnimFrameNum = 0;
                aPos.mName         = NULL;

                if (aNumAndFlags & 0x2000)
                    aPos.mPreloadFrames = theBuffer->ReadShort();
                else
                    aPos.mPreloadFrames = 0;

                if (aNumAndFlags & 0x1000)
                {
                    mMainAnimDef->mObjectNamePool.push_back(theBuffer->ReadString());
                    aPos.mName = mMainAnimDef->mObjectNamePool.back().c_str();
                }

                if (aNumAndFlags & 0x0800)
                    aPos.mTimeScale = theBuffer->ReadLong() / 65536.0;

                if ((int)theSpriteDef->mObjectDefVector.size() < aPos.mObjectNum + 1)
                    theSpriteDef->mObjectDefVector.resize(aPos.mObjectNum + 1);

                theSpriteDef->mObjectDefVector[aPos.mObjectNum].mName = aPos.mName;
                if (aPos.mIsSprite)
                    theSpriteDef->mObjectDefVector[aPos.mObjectNum].mSpriteDef =
                        &mMainAnimDef->mSpriteDefVector[aPos.mResNum];

                aCurObjectMap.insert(std::map<int, PAObjectPos>::value_type(aPos.mObjectNum, aPos));
            }
        }

        if (aFrameFlags & 0x04)            // moves
        {
            int aNumMoves = theBuffer->ReadByte();
            if (aNumMoves == 255)
                aNumMoves = theBuffer->ReadShort();

            for (int i = 0; i < aNumMoves; i++)
            {
                int aNumAndFlags = (ushort)theBuffer->ReadShort();
                int anObjectNum = aNumAndFlags & 0x3FF;
                if (anObjectNum == 1023)
                    anObjectNum = theBuffer->ReadLong();

                PAObjectPos* aPos = &aCurObjectMap.find(anObjectNum)->second;
                aPos->mTransform.mMatrix.LoadIdentity();

                if (aNumAndFlags & 0x1000)
                {
                    aPos->mTransform.mMatrix.m00 = theBuffer->ReadLong() / 65536.0;
                    aPos->mTransform.mMatrix.m01 = theBuffer->ReadLong() / 65536.0;
                    aPos->mTransform.mMatrix.m10 = theBuffer->ReadLong() / 65536.0;
                    aPos->mTransform.mMatrix.m11 = theBuffer->ReadLong() / 65536.0;
                }
                else if (aNumAndFlags & 0x4000)
                {
                    float aRot = theBuffer->ReadShort() / 1000.0;
                    float aSin = sinf(aRot);
                    float aCos = cosf(aRot);
                    if (mVersion == 2)
                        aSin = -aSin;

                    aPos->mTransform.mMatrix.m00 = aCos;
                    aPos->mTransform.mMatrix.m01 = -aSin;
                    aPos->mTransform.mMatrix.m10 = aSin;
                    aPos->mTransform.mMatrix.m11 = aCos;
                }

                SexyMatrix3 aTranslate;
                aTranslate.LoadIdentity();
                if (aNumAndFlags & 0x0800)
                {
                    aTranslate.m02 = theBuffer->ReadLong() / 20.0;
                    aTranslate.m12 = theBuffer->ReadLong() / 20.0;
                }
                else
                {
                    aTranslate.m02 = theBuffer->ReadShort() / 20.0;
                    aTranslate.m12 = theBuffer->ReadShort() / 20.0;
                }
                aPos->mTransform.mMatrix = aTranslate * aPos->mTransform.mMatrix;

                aPos->mHasSrcRect = (aNumAndFlags & 0x8000) != 0;
                if (aNumAndFlags & 0x8000)
                {
                    aPos->mSrcRect.mX      = theBuffer->ReadShort() / 20;
                    aPos->mSrcRect.mY      = theBuffer->ReadShort() / 20;
                    aPos->mSrcRect.mWidth  = theBuffer->ReadShort() / 20;
                    aPos->mSrcRect.mHeight = theBuffer->ReadShort() / 20;
                }

                if (aNumAndFlags & 0x2000)
                {
                    aPos->mColor.mRed   = theBuffer->ReadByte();
                    aPos->mColor.mGreen = theBuffer->ReadByte();
                    aPos->mColor.mBlue  = theBuffer->ReadByte();
                    aPos->mColor.mAlpha = theBuffer->ReadByte();
                }

                if (aNumAndFlags & 0x0400)
                    aPos->mAnimFrameNum = theBuffer->ReadShort();
            }
        }

        if (aFrameFlags & 0x08)            // frame label
        {
            std::string aLabel = theBuffer->ReadString();
            aLabel = StringToUpper(Remap(aLabel));
            theSpriteDef->mLabels.insert(std::map<std::string, int>::value_type(aLabel, aFrameNum));
        }

        if (aFrameFlags & 0x10)
            aFrame->mHasStop = true;

        if (aFrameFlags & 0x20)            // commands
        {
            int aNumCommands = theBuffer->ReadByte();
            aFrame->mCommandVector.resize(aNumCommands);

            for (int i = 0; i < aNumCommands; i++)
            {
                aFrame->mCommandVector[i].mCommand = Remap(theBuffer->ReadString());
                aFrame->mCommandVector[i].mParam = Remap(theBuffer->ReadString());
            }
        }

        aFrame->mFrameObjectPosVector.resize(aCurObjectMap.size());

        int aCurIdx = 0;
        for (std::map<int, PAObjectPos>::iterator anItr = aCurObjectMap.begin();
             anItr != aCurObjectMap.end(); ++anItr)
        {
            aFrame->mFrameObjectPosVector[aCurIdx] = anItr->second;
            anItr->second.mPreloadFrames = 0;
            aCurIdx++;
        }
    }

    if (aNumFrames == 0)
        theSpriteDef->mFrames.resize(1);

    for (int i = 0; i < (int)theSpriteDef->mObjectDefVector.size(); i++)
        mCRCBuffer.WriteBoolean(theSpriteDef->mObjectDefVector[i].mSpriteDef != NULL);

    return true;
}

void PopAnim::ResetAnim()
{
    // TODO: Implement
}

bool PopAnim::Play(int frame, bool constantFolded)
{
    // TODO: Implement
    return false;
}

void PopAnim::Load_Init()
{
    Clear();
}

bool PopAnim::Load_LoadPam(const std::string &theFileName)
{
    mLoadedPamFile = theFileName;
    if (mMainAnimDef != nullptr)
        return false;

    mMainSpriteInst = new PASpriteInst();
    mMainSpriteInst->mParent = nullptr;
    mMainSpriteInst->mDef = nullptr;
    mMainAnimDef = new PopAnimDef();

    Buffer aBuffer;
    std::string aDir = GetFileDir(theFileName, false);

    if (!gSexyAppBase->ReadBufferFromFile(theFileName, &aBuffer, true))
        return Fail("Unable to load file: " + theFileName);

    if (aBuffer.ReadLong() != 0xBAF01954)
        return Fail("Invalid header");

    mVersion = aBuffer.ReadLong();
    if ((uint)mVersion > 5)
        return Fail("Invalid version");

    mAnimRate = aBuffer.ReadByte();
    mAnimRect.mX      = aBuffer.ReadShort() / 20;
    mAnimRect.mY      = aBuffer.ReadShort() / 20;
    mAnimRect.mWidth  = (ushort)aBuffer.ReadShort() / 20;
    mAnimRect.mHeight = (ushort)aBuffer.ReadShort() / 20;

    int aNumImages = aBuffer.ReadShort();
    mImageVector.resize(aNumImages);

    for (int anImageIdx = 0; anImageIdx < aNumImages; anImageIdx++)
    {
        PAImage* anImage = &mImageVector[anImageIdx];
        anImage->mDrawMode = Graphics::DRAWMODE_NORMAL;

        std::string anImageFile = aBuffer.ReadString();
        std::string aRemappedName = Remap(anImageFile);
        std::string aType;

        // "name(type)" or "type$name"
        int aStart = aRemappedName.find('(');
        int anEnd = aRemappedName.find(')');
        if (aStart != std::string::npos && anEnd != std::string::npos && aStart < anEnd)
        {
            aType = Lower(aRemappedName.substr(aStart + 1, anEnd - aStart - 1));
            aRemappedName = Trim(aRemappedName.substr(0, aStart) + aRemappedName.substr(anEnd + 1));
        }
        else
        {
            int aDollarPos = aRemappedName.find('$');
            if (aDollarPos != std::string::npos)
            {
                aType = Lower(aRemappedName.substr(0, aDollarPos));
                aRemappedName = Trim(aRemappedName.substr(aDollarPos + 1));
            }
        }

        // "[cols,rows]"
        anImage->mCols = 1;
        anImage->mRows = 1;
        aStart = aRemappedName.find('[');
        anEnd = aRemappedName.find(']');
        if (aStart != std::string::npos && anEnd != std::string::npos && aStart < anEnd)
        {
            std::string aCels = Lower(aRemappedName.substr(aStart + 1, anEnd - aStart - 1));
            aRemappedName = Trim(aRemappedName.substr(0, aStart) + aRemappedName.substr(anEnd + 1));

            int aCommaPos = aCels.find(',');
            if (aCommaPos != std::string::npos)
            {
                anImage->mCols = atoi(aCels.substr(0, aCommaPos).c_str());
                anImage->mRows = atoi(aCels.substr(aCommaPos + 1).c_str());
            }
        }

        if (aType.find("add") != std::string::npos)
            anImage->mDrawMode = Graphics::DRAWMODE_ADDITIVE;

        if (mVersion >= 4)
        {
            anImage->mOrigWidth  = aBuffer.ReadShort();
            anImage->mOrigHeight = aBuffer.ReadShort();
        }
        else
        {
            anImage->mOrigWidth  = -1;
            anImage->mOrigHeight = -1;
        }

        if (mVersion == 1)
        {
            float aRot = aBuffer.ReadShort() / 1000.0;
            float aSin = sinf(aRot);
            float aCos = cosf(aRot);
            anImage->mTransform.mMatrix.m00 = aCos;
            anImage->mTransform.mMatrix.m01 = -aSin;
            anImage->mTransform.mMatrix.m10 = aSin;
            anImage->mTransform.mMatrix.m11 = aCos;
        }
        else
        {
            anImage->mTransform.mMatrix.m00 = aBuffer.ReadLong() / 65536 * 20;
            anImage->mTransform.mMatrix.m01 = aBuffer.ReadLong() / 65536 * 20;
            anImage->mTransform.mMatrix.m10 = aBuffer.ReadLong() / 65536 * 20;
            anImage->mTransform.mMatrix.m11 = aBuffer.ReadLong() / 65536 * 20;
        }
        anImage->mTransform.mMatrix.m02 = aBuffer.ReadShort() / 20.0;
        anImage->mTransform.mMatrix.m12 = aBuffer.ReadShort() / 20.0;

        anImage->mImageName = aRemappedName;

        if (anImage->mImageName.empty())
        {
            bool isNew = false;
            SharedImageRef aWhiteImage =
                gSexyAppBase->GetSharedImage("!whitepixel", "", &isNew, true);
            if (isNew)
            {
                aWhiteImage->Create(1, 1);
                aWhiteImage->SetImageMode(false, false);
                *aWhiteImage->GetBits() = 0xFFFFFFFF;
                aWhiteImage->BitsChanged();
            }
            anImage->mImages.push_back(aWhiteImage);
        }
        else
        {
            int aPos = 0;
            while (aPos < (int)aRemappedName.length())
            {
                std::string aName;
                int aCommaPos = aRemappedName.find(',', aPos);
                if (aCommaPos != std::string::npos)
                    aName = aRemappedName.substr(aPos, aCommaPos - aPos);
                else
                    aName = aRemappedName.substr(aPos);

                Load_GetImage(anImage, aDir, aName, aName);        // result ignored

                if (aCommaPos == std::string::npos)
                    break;
                aPos = aCommaPos + 1;
            }
        }

        if (!mError.empty())
            return false;

        if (mMirror && mLoadedImageIsNew)
        {
            for (int i = 0; i < (int)anImage->mImages.size(); i++)
                gSexyAppBase->MirrorImage(anImage->mImages[i]);
        }

        Load_PostImageLoadHook(anImage);
    }

    mMotionFilePos = aBuffer.mReadBitPos / 8;

    int aNumSprites = aBuffer.ReadShort();
    mMainAnimDef->mSpriteDefVector.resize(aNumSprites);
    for (int i = 0; i < aNumSprites; i++)
    {
        if (!LoadSpriteDef(&aBuffer, &mMainAnimDef->mSpriteDefVector[i]))
            return false;
    }

    if (mVersion <= 3 || aBuffer.ReadBoolean())
    {
        mMainAnimDef->mMainSpriteDef = new PASpriteDef();
        if (!LoadSpriteDef(&aBuffer, mMainAnimDef->mMainSpriteDef))
            return false;
    }

    mLoaded = true;
    mRandUsed = false;
    return true;
}

bool PopAnim::Load_LoadMod(const std::string &theFileName)
{
    PopAnimModParser aParser;
    aParser.mErrorHeader = "PopAnim Mod File Error in " + theFileName + "\r\n";
    aParser.mPopAnim = this;

    // Pass 1
    aParser.mPassNum = 1;
    if (!aParser.LoadDescriptor(theFileName))
        return false;

    if (mModPamFile.empty())
        return Fail("No Pam file specified");

    std::string aPamPath = GetPathFrom(mModPamFile, GetFileDir(theFileName, false));
    if (!Load_LoadPam(aPamPath))
        return aParser.Error("Failed to load Pam: " + mModPamFile + "\r\n\r\n" + mError);

    // Pass 2
    aParser.mPassNum = 2;
    if (!aParser.LoadDescriptor(theFileName))
        return false;

    return true;
}

SharedImageRef PopAnim::Load_GetImageHook(const std::string& theFileDir, const std::string& theOrigName, const std::string& theRemappedName)
{
    if (theRemappedName.empty())
    {
        Fail("No image file name specified");
        return {};
    }

    for (int i = 0; i < (int)mImageSearchPathVector.size(); i++)
    {
        std::string aPath = GetPathFrom(mImageSearchPathVector[i], theFileDir);

        if (aPath.length() > 0 && aPath[aPath.length() - 1] != '\\')
            aPath += "\\";

        aPath += theRemappedName;

        SharedImageRef aRef = gSexyAppBase->GetSharedImage(aPath, mMirror ? "MIRRORED" : "",
                                                           &mLoadedImageIsNew, true);
        if ((MemoryImage*)aRef != nullptr)
        {
            aRef->Palletize();
            return aRef;
        }
    }

    Fail("Unable to load image: " + theRemappedName + " (" + theOrigName + ")");
    return {};
}

bool PopAnim::Load_GetImage(PAImage* theImage, const std::string& theFileDir,
                            const std::string& theOrigName, const std::string& theRemappedName)
{
    SharedImageRef aRef = Load_GetImageHook(theFileDir, theOrigName, theRemappedName);
    if ((DDImage*)aRef == nullptr)
        return false;

    aRef->mNumCols = theImage->mCols;
    aRef->mNumRows = theImage->mRows;

    // Only for the first image of this PAImage, and only if the file gave an original size
    if (theImage->mImages.size() == 0 && theImage->mOrigWidth != -1 && theImage->mOrigHeight != -1)
    {
        theImage->mTransform.mMatrix.m02 -=
            (aRef->mWidth - theImage->mOrigWidth * mImgScale) / (aRef->mNumCols + 1);
        theImage->mTransform.mMatrix.m12 -=
            (aRef->mHeight - theImage->mOrigHeight * mImgScale) / (aRef->mNumRows + 1);
    }

    theImage->mImages.push_back(aRef);
    return true;
}

void PopAnim::Load_PostImageLoadHook(PAImage* theImage) {}

void PopAnim::Draw(Graphics *g)
{
    Widget::Draw(g);
    // TODO: Implement
}

void PopAnim::Update()
{
    Widget::Update();
    // TODO: Implement
}

void PopAnim::UpdateF(float theFrac)
{
    Widget::UpdateF(theFrac);
    // TODO: Implement
}
