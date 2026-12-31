#include "PopAnim.h"

#include "AutoCrit.h"
#include "Graphics.h"
#include "MemoryImage.h"
#include "PIEffect.h"
#include "PopAnimListener.h"
#include "SexyApp.h"
#include "SexyAppBase.h"
#include "DDImage.h"
#include "SexyMath.h"

using namespace Sexy;

PATransform PATransform::InterpolateTo(const PATransform& theNextTransform, float thePct)
{
    PATransform aNewTransform;

    aNewTransform.mMatrix.m00 = mMatrix.m00 * (1.0f - thePct) + theNextTransform.mMatrix.m00 * thePct;
    aNewTransform.mMatrix.m01 = mMatrix.m01 * (1.0f - thePct) + theNextTransform.mMatrix.m01 * thePct;
    aNewTransform.mMatrix.m10 = mMatrix.m10 * (1.0f - thePct) + theNextTransform.mMatrix.m10 * thePct;
    aNewTransform.mMatrix.m11 = mMatrix.m11 * (1.0f - thePct) + theNextTransform.mMatrix.m11 * thePct;
    aNewTransform.mMatrix.m02 = mMatrix.m02 * (1.0f - thePct) + theNextTransform.mMatrix.m02 * thePct;
    aNewTransform.mMatrix.m12 = mMatrix.m12 * (1.0f - thePct) + theNextTransform.mMatrix.m12 * thePct;

    return aNewTransform;
}

PATransform PATransform::TransformSrc(const PATransform &theSrcTransform)
{
    const SexyMatrix3& aSrc = theSrcTransform.mMatrix;

    PATransform aNewTransform;

    aNewTransform.mMatrix.m00 = aSrc.m00 * mMatrix.m00 + aSrc.m10 * mMatrix.m01;
    aNewTransform.mMatrix.m01 = aSrc.m11 * mMatrix.m01 + mMatrix.m00 * aSrc.m01;
    aNewTransform.mMatrix.m10 = mMatrix.m11 * aSrc.m10 + mMatrix.m10 * aSrc.m00;
    aNewTransform.mMatrix.m11 = mMatrix.m10 * aSrc.m01 + aSrc.m11 * mMatrix.m11;
    aNewTransform.mMatrix.m02 = aSrc.m02 * mMatrix.m00 + mMatrix.m02 + aSrc.m12 * mMatrix.m01;
    aNewTransform.mMatrix.m12 = mMatrix.m10 * aSrc.m02 + mMatrix.m12 + aSrc.m12 * mMatrix.m11;

    return aNewTransform;
}

PASpriteInst::~PASpriteInst()
{
    for (int i = 0; i < (int)mChildren.size(); i++)
        delete mChildren[i].mSpriteInst;

    while (!mParticleEffectVector.empty())
    {
        delete mParticleEffectVector.back().mEffect;
        mParticleEffectVector.pop_back();
    }
}

int PASpriteDef::GetLabelFrame(const std::string &theFrameLabel)
{
    std::string anUpperLabel = StringToUpper(theFrameLabel);

    std::map<std::string, int>::iterator anItr = mLabels.find(anUpperLabel);
    if (anItr == mLabels.end())
        return -1;

    return anItr->second;
}

PopAnimModParser::PopAnimModParser()
{
    mCmdSep = 2;
}

bool PopAnimModParser::Error(const std::string &theError)
{
    if (gSexyApp != nullptr)
    {
        std::string aFullError = mErrorHeader + theError;

        if (mCurrentLine.length() > 0)
        {
            aFullError += " on Line " + StrFormat("%d:\r\n\r\n", mCurrentLineNum)
                          + WStringToString(mCurrentLine);
        }

        gSexyApp->Popup(aFullError);
    }

    return false;
}

static bool WildcardMatches(const std::string& theString, const std::string& thePattern)
{
    static std::string aUnused; // constructed on first call, never read

    if (thePattern.length() == 0)
        return false;

    if (thePattern[0] != '*')
    {
        // No wildcard: exact, case-sensitive
        if (thePattern[thePattern.length() - 1] != '*')
            return thePattern == theString;

        // "abc*": prefix
        if (theString.length() < thePattern.length() - 1)
            return false;

        return strnicmp(thePattern.c_str(), theString.c_str(), thePattern.length() - 1) == 0;
    }

    if (thePattern.length() == 1)
        return true;

    // "*abc": suffix
    if (thePattern[thePattern.length() - 1] != '*')
    {
        if (theString.length() < thePattern.length() - 1)
            return false;

        return stricmp(thePattern.c_str() + 1,
                       theString.c_str() + theString.length() - thePattern.length() + 1) == 0;
    }

    // "*abc*": substring
    int aMatchLen = thePattern.length() - 2;
    int aLastStart = theString.length() - aMatchLen;

    for (int i = 0; i <= aLastStart; i++)
    {
        int j;
        for (j = 0; j < aMatchLen; j++)
        {
            if (toupper((unsigned char)thePattern[j + 1]) != toupper((unsigned char)theString[i + j]))
                break;
        }

        if (j >= aMatchLen)
            return true;
    }

    return false;
}

void PopAnimModParser::SetParamHelper(PASpriteDef *theSpriteDef, const std::string& theCommandName, int* theOccurrence, const std::string& theNewParam)
{
    if (*theOccurrence == 0)
        return;

    for (int i = 0; i < (int)theSpriteDef->mFrames.size(); i++)
    {
        PAFrame* aFrame = &theSpriteDef->mFrames[i];

        for (int j = 0; j < (int)aFrame->mCommandVector.size(); j++)
        {
            PACommand* aCommand = &aFrame->mCommandVector[j];

            if (WildcardMatches(aCommand->mCommand, theCommandName))
            {
                if (*theOccurrence <= 1)
                    aCommand->mParam = theNewParam;

                if (--(*theOccurrence) == 0)
                    return;
            }
        }
    }
}

bool PopAnimModParser::HandleCommand(const ListDataElement &theParams)
{
    std::wstring aCommand = ((SingleDataElement*)theParams.mElementVector[0])->mString;
    int aNumParams = (int)theParams.mElementVector.size() - 1;

    if (aCommand == L"SetPamFile")
    {
        if (mPassNum == 1)
        {
            if (aNumParams != 1)
                return Error("Invalid Number of Parameters");

            // The first SetPamFile wins
            if (mPopAnim->mModPamFile.length() == 0)
            {
                std::wstring aFileName;
                if (!DataToString(theParams.mElementVector[1], &aFileName))
                    Error("Invalid Paramater Type");

                mPopAnim->mModPamFile = ToString(aFileName);
            }
        }
    }
    else if (aCommand == L"Remap")
    {
        if (mPassNum == 1)
        {
            if (aNumParams != 2)
                return Error("Invalid Number of Parameters");

            std::wstring aWildcard;
            if (!DataToString(theParams.mElementVector[1], &aWildcard))
                Error("Invalid Paramater Type");

            std::wstring aReplacement;
            if (!DataToString(theParams.mElementVector[2], &aReplacement))
                Error("Invalid Paramater Type");

            mPopAnim->Load_AddRemap(ToString(aWildcard), ToString(aReplacement));
        }
    }
    else if (aCommand == L"Colorize" || aCommand == L"HueShift")
    {
        if (mPassNum == 2)
        {
            std::wstring aWildcard;
            if (!DataToString(theParams.mElementVector[1], &aWildcard))
                Error("Invalid Paramater Type");

            bool aFound = false;

            for (int i = 0; i < (int)mPopAnim->mImageVector.size(); i++)
            {
                PAImage* anImage = &mPopAnim->mImageVector[i];

                for (int j = 0; j < (int)anImage->mImages.size(); j++)
                {
                    if (!WildcardMatches(anImage->mImageName, ToString(aWildcard)))
                        continue;

                    if (aCommand == L"Colorize")
                    {
                        std::vector<int> aValues;
                        if (!DataToIntVector(theParams.mElementVector[2], &aValues) ||
                            (aValues.size() != 3 && aValues.size() != 4))
                        {
                            Error("Invalid Paramater Type");
                        }

                        Color aColor;
                        if (aValues.size() == 3)
                            aColor = Color(aValues[0], aValues[1], aValues[2]);
                        else
                            aColor = Color(aValues[0], aValues[1], aValues[2], aValues[3]);

                        gSexyApp->ColorizeImage(anImage->mImages[j].operator->(), aColor);
                    }
                    else
                    {
                        int aHue = 0;
                        if (!DataToInt(theParams.mElementVector[2], &aHue))
                            return false;

                        gSexyApp->RotateImageHue((MemoryImage*)anImage->mImages[j], aHue);
                    }

                    aFound = true;
                }
            }

            if (!aFound)
                return Error("Unable to locate specified element");
        }
    }
    else if (aCommand == L"SetParam")
    {
        if (mPassNum == 2)
        {
            if (aNumParams != 2)
                return Error("Invalid Number of Parameters");

            std::wstring aName;
            if (!DataToString(theParams.mElementVector[1], &aName))
                Error("Invalid Paramater Type");

            std::wstring aNewParam;
            if (!DataToString(theParams.mElementVector[2], &aNewParam))
                Error("Invalid Paramater Type");

            // "name[N]" changes only the Nth match
            int anOccurrence = -1;
            int aBracketPos = aName.find(L"[");
            if (aBracketPos != std::wstring::npos)
            {
                anOccurrence = _wtoi(aName.c_str() + aBracketPos + 1);
                aName = aName.substr(0, aBracketPos);
            }

            SetParamHelper(mPopAnim->mMainAnimDef->mMainSpriteDef,
                           ToString(aName), &anOccurrence, ToString(aNewParam));

            for (int i = 0; i < (int)mPopAnim->mMainAnimDef->mSpriteDefVector.size(); i++)
            {
                SetParamHelper(&mPopAnim->mMainAnimDef->mSpriteDefVector[i],
                               ToString(aName), &anOccurrence, ToString(aNewParam));
            }
        }
    }
    else
    {
        Error("Unknown Command");
        return false;
    }

    return true;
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

PopAnim *PopAnim::Duplicate()
{
    return new PopAnim(*this);
}

bool PopAnim::IsActive()
{
    return mAnimRunning || HasParticles(mMainSpriteInst);
}

bool PopAnim::HasParticles(PASpriteInst *theSpriteInst)
{
    if (theSpriteInst == nullptr)
        return false;

    if (!theSpriteInst->mParticleEffectVector.empty())
        return true;

    for (int i = 0; i < (int)theSpriteInst->mChildren.size(); i++)
    {
        PASpriteInst* aChildInst = theSpriteInst->mChildren[i].mSpriteInst;
        if (aChildInst != nullptr && HasParticles(aChildInst))
            return true;
    }

    return false;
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

void PopAnim::ResetAnimHelper(PASpriteInst* theSpriteInst)
{
    theSpriteInst->mFrameNum = 0.0f;
    theSpriteInst->mFrameRepeats = 0;
    theSpriteInst->mDelayFrames = 0;
    theSpriteInst->mLastUpdated = -1;
    theSpriteInst->mOnNewFrame = true;

    for (int i = 0; i < (int)theSpriteInst->mParticleEffectVector.size(); i++)
        theSpriteInst->mParticleEffectVector[i].mEffect->ResetAnim();

    for (int i = 0; i < (int)theSpriteInst->mChildren.size(); i++)
    {
        PASpriteInst* aChild = theSpriteInst->mChildren[i].mSpriteInst;

        if (aChild != nullptr)
            ResetAnimHelper(aChild);
    }

    mTransDirty = true;
}

void PopAnim::ResetAnim()
{
    ResetAnimHelper(mMainSpriteInst);
    CleanParticles(mMainSpriteInst, true);
    mAnimRunning = false;
    GetToFirstFrame();
}

bool PopAnim::Play(int theFrameNum, bool resetAnim)
{
    if (!SetupSpriteInst())
        return false;

    if (theFrameNum >= (int)mMainSpriteInst->mDef->mFrames.size())
    {
        mAnimRunning = false;
        return false;
    }

    if (mMainSpriteInst->mFrameNum != (float)theFrameNum)
        ResetAnim();

    mPaused = false;
    mAnimRunning = true;
    mMainSpriteInst->mDelayFrames = 0;
    mMainSpriteInst->mFrameNum = (float)theFrameNum;
    mMainSpriteInst->mFrameRepeats = 0;

    CleanParticles(mMainSpriteInst, true);
    DoFramesHit(mMainSpriteInst, nullptr);
    MarkDirty();
    return true;
}

bool PopAnim::Play(const std::string& theFrameLabel, bool resetAnim)
{
    mAnimRunning = false;

    if (mMainAnimDef->mMainSpriteDef != nullptr)
    {
        if (!SetupSpriteInst())
            return false;

        int aFrameNum = mMainAnimDef->mMainSpriteDef->GetLabelFrame(theFrameLabel);
        if (aFrameNum == -1)
            return false;

        mLastPlayedFrameLabel = theFrameLabel;
        return Play(aFrameNum, resetAnim);
    }

    // With no main sprite, the string is used as the sprite name instead
    SetupSpriteInst(theFrameLabel);
    return Play(mMainSpriteInst->mDef->mWorkAreaStart, resetAnim);
}

void PopAnim::DoFramesHit(PASpriteInst* theSpriteInst, PAObjectPos* theObjectPos)
{
    PAFrame* aFrame = &theSpriteInst->mDef->mFrames[(unsigned int)theSpriteInst->mFrameNum];

    FrameHit(theSpriteInst, aFrame, theObjectPos);

    for (int i = 0; i < (int)aFrame->mFrameObjectPosVector.size(); i++)
    {
        PAObjectPos* anObjectPos = &aFrame->mFrameObjectPosVector[i];

        if (anObjectPos->mIsSprite)
        {
            PASpriteInst* aChild = theSpriteInst->mChildren[anObjectPos->mObjectNum].mSpriteInst;

            if (aChild != nullptr)
                DoFramesHit(aChild, anObjectPos);
        }
    }
}

void PopAnim::InitSpriteInst(PASpriteInst *theSpriteInst, PASpriteDef *theSpriteDef)
{
    theSpriteInst->mFrameNum = 0.0f;
    theSpriteInst->mFrameRepeats = 0;
    theSpriteInst->mDelayFrames = 0;
    theSpriteInst->mDef = theSpriteDef;
    theSpriteInst->mLastUpdated = -1;
    theSpriteInst->mOnNewFrame = true;

    theSpriteInst->mChildren.clear();
    theSpriteInst->mChildren.resize(theSpriteDef->mObjectDefVector.size());

    for (int i = 0; i < (int)theSpriteDef->mObjectDefVector.size(); i++)
    {
        PAObjectDef* anObjectDef = &theSpriteDef->mObjectDefVector[i];
        PAObjectInst* anObjectInst = &theSpriteInst->mChildren[i];

        anObjectInst->mColorMult = Color::White;
        anObjectInst->mName = anObjectDef->mName;

        PASpriteDef* aChildDef = anObjectDef->mSpriteDef;
        if (aChildDef != nullptr)
        {
            PASpriteInst* aChildInst = new PASpriteInst();
            aChildInst->mParent = theSpriteInst;
            InitSpriteInst(aChildInst, aChildDef);
            anObjectInst->mSpriteInst = aChildInst;
        }
    }

    if (theSpriteInst == mMainSpriteInst)
        GetToFirstFrame();
}

bool PopAnim::SetupSpriteInst(const std::string &theName)
{
    if (mMainSpriteInst == nullptr)
        return false;

    // Already set up, and no particular sprite was asked for
    if (mMainSpriteInst->mDef != nullptr && theName.empty())
        return true;

    if (mMainAnimDef->mMainSpriteDef != nullptr)
    {
        InitSpriteInst(mMainSpriteInst, mMainAnimDef->mMainSpriteDef);
        return true;
    }

    if (mMainAnimDef->mSpriteDefVector.empty())
        return false;

    std::string aName = theName;
    if (aName.empty())
        aName = "main";

    PASpriteDef* aWantedDef = nullptr;
    for (int i = 0; i < (int)mMainAnimDef->mSpriteDefVector.size(); i++)
    {
        if (mMainAnimDef->mSpriteDefVector[i].mName != nullptr &&
            _stricmp(mMainAnimDef->mSpriteDefVector[i].mName, aName.c_str()) == 0)
        {
            aWantedDef = &mMainAnimDef->mSpriteDefVector[i];
        }
    }

    if (aWantedDef == nullptr)
        aWantedDef = &mMainAnimDef->mSpriteDefVector[0];

    if (aWantedDef != mMainSpriteInst->mDef)
    {
        if (mMainSpriteInst->mDef != nullptr)
        {
            delete mMainSpriteInst;
            mMainSpriteInst = new PASpriteInst();
            mMainSpriteInst->mParent = nullptr;
        }

        InitSpriteInst(mMainSpriteInst, aWantedDef);
        mTransDirty = true;
    }

    return true;
}

void PopAnim::GetToFirstFrame()
{
    while (mMainSpriteInst->mDef != nullptr &&
           mMainSpriteInst->mFrameNum < mMainSpriteInst->mDef->mWorkAreaStart)
    {
        bool wasAnimRunning = mAnimRunning;
        bool wasPaused = mPaused;

        // Force the animation to advance for this one tick
        mAnimRunning = true;
        mPaused = false;

        Update();
        if (gSexyApp->mVSyncUpdates)
            UpdateF(1.0f);

        mAnimRunning = wasAnimRunning;
        mPaused = wasPaused;
    }
}

void PopAnim::AnimUpdate(float theFrac)
{
    if (!mAnimRunning)
        return;

    mTransDirty = true;
    IncSpriteInstFrame(mMainSpriteInst, nullptr, theFrac);
    PrepSpriteInstFrame(mMainSpriteInst, nullptr);
    MarkDirty();
}

void PopAnim::IncSpriteInstFrame(PASpriteInst* theSpriteInst, PAObjectPos* theObjectPos, float theFrac)
{
    int aLastFrameNum = (int)theSpriteInst->mFrameNum;
    PAFrame* aFrame = &theSpriteInst->mDef->mFrames[aLastFrameNum];

    if (aFrame->mHasStop)
        return;

    float aTimeScale = (theObjectPos != nullptr) ? theObjectPos->mTimeScale : 1.0f;

    theSpriteInst->mFrameNum += theSpriteInst->mDef->mAnimRate / (1000.0 / gSexyAppBase->mFrameTime)
                                * theFrac / aTimeScale;

    if (theSpriteInst == mMainSpriteInst)
    {
        if (!theSpriteInst->mDef->mFrames.back().mHasStop)
        {
            if ((int)theSpriteInst->mFrameNum >= theSpriteInst->mDef->mWorkAreaStart
                                                 + theSpriteInst->mDef->mWorkAreaDuration + 1)
            {
                theSpriteInst->mFrameRepeats++;
                theSpriteInst->mFrameNum -= theSpriteInst->mDef->mWorkAreaDuration + 1;
            }
        }
        else if ((int)theSpriteInst->mFrameNum >= theSpriteInst->mDef->mWorkAreaStart
                                                  + theSpriteInst->mDef->mWorkAreaDuration)
        {
            theSpriteInst->mOnNewFrame = true;
            theSpriteInst->mFrameNum = (float)(theSpriteInst->mDef->mWorkAreaStart
                                               + theSpriteInst->mDef->mWorkAreaDuration);

            if (theSpriteInst->mDef->mWorkAreaDuration != 0)
            {
                mAnimRunning = false;

                if (mListener != nullptr)
                    mListener->PopAnimStopped(mId);
                return;
            }

            theSpriteInst->mFrameRepeats++;
        }
    }
    else if ((int)theSpriteInst->mFrameNum >= (int)theSpriteInst->mDef->mFrames.size())
    {
        theSpriteInst->mFrameRepeats++;
        theSpriteInst->mFrameNum -= (int)theSpriteInst->mDef->mFrames.size();
    }

    theSpriteInst->mOnNewFrame = (int)theSpriteInst->mFrameNum != aLastFrameNum;

    if (theSpriteInst->mOnNewFrame && theSpriteInst->mDelayFrames > 0)
    {
        theSpriteInst->mOnNewFrame = false;
        theSpriteInst->mFrameNum = (float)aLastFrameNum;
        theSpriteInst->mDelayFrames--;
        return;
    }

    for (int i = 0; i < (int)aFrame->mFrameObjectPosVector.size(); i++)
    {
        PAObjectPos* anObjectPos = &aFrame->mFrameObjectPosVector[i];

        if (anObjectPos->mIsSprite)
        {
            IncSpriteInstFrame(theSpriteInst->mChildren[anObjectPos->mObjectNum].mSpriteInst,
                               anObjectPos, theFrac / aTimeScale);
        }
    }
}

void PopAnim::PrepSpriteInstFrame(PASpriteInst* theSpriteInst, PAObjectPos* theObjectPos)
{
    PAFrame* aFrame = &theSpriteInst->mDef->mFrames[(unsigned int)theSpriteInst->mFrameNum];

    if (theSpriteInst->mOnNewFrame)
        FrameHit(theSpriteInst, aFrame, theObjectPos);

    if (aFrame->mHasStop)
    {
        if (theSpriteInst == mMainSpriteInst)
        {
            mAnimRunning = false;

            if (mListener != nullptr)
                mListener->PopAnimStopped(mId);
        }
        return;
    }

    for (int i = 0; i < (int)aFrame->mFrameObjectPosVector.size(); i++)
    {
        PAObjectPos* anObjectPos = &aFrame->mFrameObjectPosVector[i];

        if (anObjectPos->mIsSprite)
        {
            PASpriteInst* aChild = theSpriteInst->mChildren[anObjectPos->mObjectNum].mSpriteInst;

            if (aChild != nullptr)
            {
                int aPhysFrameNum = (int)theSpriteInst->mFrameNum
                                    + theSpriteInst->mDef->mFrames.size() * theSpriteInst->mFrameRepeats;

                // The child wasn't updated on this frame or the one before, so restart it
                if (aChild->mLastUpdated != aPhysFrameNum - 1 && aChild->mLastUpdated != aPhysFrameNum)
                {
                    aChild->mFrameNum = 0.0f;
                    aChild->mFrameRepeats = 0;
                    aChild->mDelayFrames = 0;
                    aChild->mOnNewFrame = true;
                }

                PrepSpriteInstFrame(aChild, anObjectPos);
                aChild->mLastUpdated = aPhysFrameNum;
            }
        }
    }
}

void PopAnim::FrameHit(PASpriteInst* theSpriteInst, PAFrame* theFrame, PAObjectPos* theObjectPos)
{
    theSpriteInst->mOnNewFrame = false;

    // Run child sprites ahead by their preload frames
    for (int i = 0; i < (int)theFrame->mFrameObjectPosVector.size(); i++)
    {
        PAObjectPos* anObjectPos = &theFrame->mFrameObjectPosVector[i];

        if (anObjectPos->mIsSprite)
        {
            PASpriteInst* aChild = theSpriteInst->mChildren[anObjectPos->mObjectNum].mSpriteInst;

            if (aChild != nullptr)
            {
                for (int j = 0; j < anObjectPos->mPreloadFrames; j++)
                {
                    IncSpriteInstFrame(aChild, anObjectPos,
                        (float)(1000.0 / gSexyAppBase->mFrameTime / theSpriteInst->mDef->mAnimRate));
                }
            }
        }
    }

    for (int i = 0; i < (int)theFrame->mCommandVector.size(); i++)
    {
        PACommand* aCommand = &theFrame->mCommandVector[i];

        if (mListener != nullptr &&
            mListener->PopAnimCommand(mId, theSpriteInst, aCommand->mCommand, aCommand->mParam))
        {
            continue;
        }

        if (Lower(aCommand->mCommand) == "delay")
        {
            int aCommaPos = aCommand->mParam.find(",");

            if (aCommaPos != std::string::npos)
            {
                int aMin = atoi(Trim(aCommand->mParam.substr(0, aCommaPos)).c_str());
                int aMax = atoi(Trim(aCommand->mParam.substr(aCommaPos + 1)).c_str());

                if (aMax <= aMin)
                    aMax = aMin + 1;

                theSpriteInst->mDelayFrames = aMin + Rand() % (aMax - aMin);
            }
            else
            {
                theSpriteInst->mDelayFrames = atoi(Trim(aCommand->mParam).c_str());
            }
        }
        else if (Lower(aCommand->mCommand) == "playsample")
        {
            std::string aParams = aCommand->mParam;
            double aVolume = 1.0;
            int aPan = 0;
            double aNumSteps = 0.0;
            std::string aSampleName;
            bool aFirstParam = true;

            while (!aParams.empty())
            {
                std::string aParam;
                int aCommaPos = aParams.find(",");

                if (aCommaPos == std::string::npos)
                    aParam = aParams;
                else
                    aParam = aParams.substr(0, aCommaPos);

                if (aFirstParam)
                {
                    aSampleName = aParam;
                    aFirstParam = false;
                }
                else
                {
                    int aSpacePos;
                    while ((aSpacePos = aParam.find(" ")) != std::string::npos)
                        aParam.erase(aParam.begin() + aSpacePos);

                    if (strnicmp(aParam.c_str(), "volume=", 7) == 0)
                        StringToDouble(aParam.substr(7), &aVolume);
                    else if (strnicmp(aParam.c_str(), "pan=", 4) == 0)
                        StringToInt(aParam.substr(4), &aPan);
                    else if (strnicmp(aParam.c_str(), "steps=", 6) == 0)
                        StringToDouble(aParam.substr(6), &aNumSteps);
                }

                if (aCommaPos == std::string::npos)
                    break;

                aParams = aParams.substr(aCommaPos + 1);
            }

            if (mListener != nullptr)
                mListener->PopAnimPlaySample(aSampleName, aPan, aVolume, aNumSteps);
        }
        else if (Lower(aCommand->mCommand) == "addparticleeffect")
        {
            std::string aParams = aCommand->mParam;

            PAParticleEffect aParticleEffect;
            aParticleEffect.mXOfs = 0.0;
            aParticleEffect.mYOfs = 0.0;
            aParticleEffect.mBehind = false;
            aParticleEffect.mAttachEmitter = false;
            aParticleEffect.mEffect = nullptr;
            aParticleEffect.mTransform = false;
            aParticleEffect.mLastUpdated = mUpdateCnt;

            bool aOnce = false;
            std::string aName;
            bool aFirstParam = true;

            while (!aParams.empty())
            {
                std::string aParam;
                int aCommaPos = aParams.find(",");

                if (aCommaPos == std::string::npos)
                    aParam = aParams;
                else
                    aParam = aParams.substr(0, aCommaPos);

                aParam = Trim(aParam);

                if (aFirstParam)
                {
                    aParticleEffect.mName = aParam;
                    aName = aParam;
                    aFirstParam = false;
                }
                else
                {
                    int aSpacePos;
                    while ((aSpacePos = aParam.find(" ")) != std::string::npos)
                        aParam.erase(aParam.begin() + aSpacePos);

                    if (strnicmp(aParam.c_str(), "x=", 2) == 0)
                        StringToDouble(aParam.substr(2), &aParticleEffect.mXOfs);
                    else if (strnicmp(aParam.c_str(), "y=", 2) == 0)
                        StringToDouble(aParam.substr(2), &aParticleEffect.mYOfs);
                    else if (stricmp(aParam.c_str(), "attachemitter") == 0)
                        aParticleEffect.mAttachEmitter = true;
                    else if (stricmp(aParam.c_str(), "once") == 0)
                        aOnce = true;
                    else if (stricmp(aParam.c_str(), "behind") == 0)
                        aParticleEffect.mBehind = true;
                    else if (stricmp(aParam.c_str(), "transform") == 0)
                        aParticleEffect.mTransform = true;
                }

                if (aCommaPos == std::string::npos)
                    break;

                aParams = aParams.substr(aCommaPos + 1);
            }

            if (aOnce)
            {
                for (int j = 0; j < (int)theSpriteInst->mParticleEffectVector.size(); j++)
                {
                    // Leaves the whole function, not just this command
                    if (theSpriteInst->mParticleEffectVector[j].mName == aName)
                        return;
                }
            }

            std::string aParentPath = GetPathFrom("..\\" + aName + "\\" + aName, GetFileDir(mLoadedPamFile));
            std::string aLocalPath = GetPathFrom(aName + "\\" + aName, GetFileDir(mLoadedPamFile));

            if (mListener != nullptr)
                aParticleEffect.mEffect = mListener->PopAnimLoadParticleEffect(aName);

            if (aParticleEffect.mEffect == nullptr)
            {
                ResourceManager::ResourceRef aRef = gSexyAppBase->mResourceManager->GetResourceRefFromPath(aLocalPath + ".ppf");

                if ((PIEffect*)aRef == nullptr)
                    aRef = gSexyAppBase->mResourceManager->GetResourceRefFromPath(aParentPath + ".ppf");

                if ((PIEffect*)aRef == nullptr)
                {
                    aRef = gSexyAppBase->mResourceManager->GetResourceRef(
                        ResourceManager::ResType_PIEffect, "PIEFFECT_" + Upper(aName));
                }

                if ((PIEffect*)aRef != nullptr)
                {
                    aParticleEffect.mEffect = ((PIEffect*)aRef)->Duplicate();
                    aParticleEffect.mResourceRef = aRef;
                }
            }

            if (aParticleEffect.mEffect == nullptr)
            {
                aParticleEffect.mEffect = new PIEffect();

                if (!aParticleEffect.mEffect->LoadEffect(aLocalPath + ".ppf") &&
                    !aParticleEffect.mEffect->LoadEffect(aParentPath + ".ppf") &&
                    !aParticleEffect.mEffect->LoadEffect(aLocalPath + ".ip3"))
                {
                    delete aParticleEffect.mEffect;
                    aParticleEffect.mEffect = nullptr;
                }

                if (aParticleEffect.mEffect == nullptr)
                    continue;
            }

            if (!mRandUsed)
            {
                mRandUsed = true;
                mRand.SRand(Rand());
            }

            PIEffect* anEffect = aParticleEffect.mEffect;

            if (anEffect->mRandSeeds.size() != 0)
                anEffect->mRand.SRand(anEffect->mRandSeeds[mRand.Next() % anEffect->mRandSeeds.size()]);
            else
                anEffect->mRand.SRand(mRand.Next());

            anEffect->mWantsSRand = false;

            int anUpdateCount = (int)(theObjectPos->mPreloadFrames / theObjectPos->mTimeScale
                                      / theSpriteInst->mDef->mAnimRate * 100.0 + 0.5);
            for (int j = 0; j < anUpdateCount; j++)
                anEffect->Update();

            theSpriteInst->mParticleEffectVector.push_back(aParticleEffect);
        }
    }
}

void PopAnim::UpdateTransforms(PASpriteInst *theSpriteInst, PATransform *theTransform, const Color &theColor, bool parentFrozen)
{
    if (theTransform != nullptr)
        theSpriteInst->mCurTransform = *theTransform;
    else
        theSpriteInst->mCurTransform.mMatrix = mTransform;

    theSpriteInst->mCurColor = theColor;

    PAFrame* aFrame = &theSpriteInst->mDef->mFrames[(uint)theSpriteInst->mFrameNum];

    PATransform aNewTransform;
    Color aNewColor;

    bool isFrozen = parentFrozen || theSpriteInst->mDelayFrames > 0 || aFrame->mHasStop;

    // Child sprites
    for (int i = 0; i < (int)aFrame->mFrameObjectPosVector.size(); i++)
    {
        PAObjectPos* anObjectPos = &aFrame->mFrameObjectPosVector[i];
        if (anObjectPos->mIsSprite)
        {
            CalcObjectPos(theSpriteInst, i, isFrozen, &aNewTransform, &aNewColor);

            if (theTransform != nullptr)
                aNewTransform = theTransform->TransformSrc(aNewTransform);

            UpdateTransforms(theSpriteInst->mChildren[anObjectPos->mObjectNum].mSpriteInst,
                             &aNewTransform, aNewColor, isFrozen);
        }
    }

    // Attached particle emitters
    for (int i = 0; i < (int)theSpriteInst->mParticleEffectVector.size(); i++)
    {
        PAParticleEffect* aParticleEffect = &theSpriteInst->mParticleEffectVector[i];
        if (aParticleEffect->mAttachEmitter)
        {
            SexyTransform2D aTrans;

            if (aParticleEffect->mTransform)
            {
                aTrans.Translate(aParticleEffect->mEffect->mWidth * 0.5f,
                                 aParticleEffect->mEffect->mHeight * 0.5f);
                aTrans = theSpriteInst->mCurTransform.mMatrix * aTrans;
            }
            else
            {
                SexyVector2 aPos = theSpriteInst->mCurTransform.mMatrix *
                    SexyVector2(aParticleEffect->mXOfs, aParticleEffect->mYOfs);
                aTrans.Translate(aPos.x, aPos.y);
            }

            aParticleEffect->mEffect->mEmitterTransform = aTrans;
            aParticleEffect->mEffect->mEmitterTransform.Translate(mParticleAttachOffset.mX,
                                                                  mParticleAttachOffset.mY);
        }
    }
}

void PopAnim::UpdateParticles(PASpriteInst* theSpriteInst, PAObjectPos* theObjectPos)
{
    if (theSpriteInst == nullptr)
        return;

    for (int i = 0; i < (int)theSpriteInst->mParticleEffectVector.size(); i++)
    {
        PAParticleEffect* aParticleEffect = &theSpriteInst->mParticleEffectVector[i];
        PIEffect* anEffect = aParticleEffect->mEffect;

        SexyVector2 aPos(0.0f, 0.0f);
        if (!aParticleEffect->mAttachEmitter)
        {
            aPos = theSpriteInst->mCurTransform.mMatrix *
                   SexyVector2((float)aParticleEffect->mXOfs, (float)aParticleEffect->mYOfs);
        }

        anEffect->mDrawTransform.LoadIdentity();
        anEffect->mDrawTransform.Translate(aPos.x, aPos.y);

        if (mMirror)
        {
            anEffect->mDrawTransform.Translate((float)-(mAnimRect.mWidth / 2), 0.0f);
            anEffect->mDrawTransform.Scale(-1.0f, 1.0f);
            anEffect->mDrawTransform.Translate((float)(mAnimRect.mWidth / 2), 0.0f);
        }

        anEffect->mDrawTransform.Scale(mDrawScale, mDrawScale);

        if (aParticleEffect->mTransform && theObjectPos != NULL)
            anEffect->mAnimSpeed = (float)(1.0 / theObjectPos->mTimeScale);

        anEffect->Update();
        aParticleEffect->mLastUpdated = mUpdateCnt;

        if (!anEffect->IsActive())
        {
            delete anEffect;
            theSpriteInst->mParticleEffectVector.erase(theSpriteInst->mParticleEffectVector.begin() + i);
            i--;
        }
    }

    PAFrame* aFrame = &theSpriteInst->mDef->mFrames[(unsigned int)theSpriteInst->mFrameNum];

    for (int i = 0; i < (int)aFrame->mFrameObjectPosVector.size(); i++)
    {
        PAObjectPos* anObjectPos = &aFrame->mFrameObjectPosVector[i];

        if (anObjectPos->mIsSprite)
            UpdateParticles(theSpriteInst->mChildren[anObjectPos->mObjectNum].mSpriteInst, anObjectPos);
    }
}

void PopAnim::CleanParticles(PASpriteInst* theSpriteInst, bool force)
{
    if (theSpriteInst == nullptr)
        return;

    for (int i = 0; i < (int)theSpriteInst->mParticleEffectVector.size(); i++)
    {
        PAParticleEffect* aParticleEffect = &theSpriteInst->mParticleEffectVector[i];

        if (aParticleEffect->mLastUpdated != mUpdateCnt || force)
        {
            delete aParticleEffect->mEffect;
            theSpriteInst->mParticleEffectVector.erase(theSpriteInst->mParticleEffectVector.begin() + i);
            i--;
        }
    }

    for (int i = 0; i < (int)theSpriteInst->mChildren.size(); i++)
    {
        PASpriteInst* aChild = theSpriteInst->mChildren[i].mSpriteInst;

        if (aChild != nullptr)
            CleanParticles(aChild, force);
    }
}

void PopAnim::CalcObjectPos(PASpriteInst *theSpriteInst, int theObjectPosIdx, bool frozen, PATransform *theTransform, Color *theColor)
{
    PAFrame* aFrame = &theSpriteInst->mDef->mFrames[(uint)theSpriteInst->mFrameNum];
    PAObjectPos* anObjectPos = &aFrame->mFrameObjectPosVector[theObjectPosIdx];
    PAObjectInst* anObjectInst = &theSpriteInst->mChildren[anObjectPos->mObjectNum];

    // This object in the previous, next and following frames
    PAObjectPos* aPosArray[3] = { nullptr, nullptr, nullptr };
    int anOffsets[3] = { (int)theSpriteInst->mDef->mFrames.size() - 1, 1, 2 };

    if (theSpriteInst == mMainSpriteInst &&
        theSpriteInst->mFrameNum >= theSpriteInst->mDef->mWorkAreaStart)
    {
        anOffsets[0] = theSpriteInst->mDef->mWorkAreaDuration - 1;
    }

    PATransform aTransform;
    Color aColor;

    if (mInterpolate && !frozen)
    {
        for (int anOffsetNum = 0; anOffsetNum < 3; anOffsetNum++)
        {
            PAFrame* aCheckFrame = &theSpriteInst->mDef->mFrames[
                ((uint)theSpriteInst->mFrameNum + anOffsets[anOffsetNum])
                    % theSpriteInst->mDef->mFrames.size()];

            if (theSpriteInst == mMainSpriteInst &&
                theSpriteInst->mFrameNum >= theSpriteInst->mDef->mWorkAreaStart)
            {
                // Wrap within the work area
                aCheckFrame = &theSpriteInst->mDef->mFrames[
                    ((int)theSpriteInst->mFrameNum + anOffsets[anOffsetNum]
                        - theSpriteInst->mDef->mWorkAreaStart)
                        % (theSpriteInst->mDef->mWorkAreaDuration + 1)
                    + theSpriteInst->mDef->mWorkAreaStart];
            }
            else
            {
                aCheckFrame = &theSpriteInst->mDef->mFrames[
                    ((uint)theSpriteInst->mFrameNum + anOffsets[anOffsetNum])
                        % theSpriteInst->mDef->mFrames.size()];
            }

            if (aFrame->mHasStop)
                aCheckFrame = aFrame;

            // Try the same slot first, then search by object number
            if (theObjectPosIdx < (int)aCheckFrame->mFrameObjectPosVector.size())
            {
                aPosArray[anOffsetNum] = &aCheckFrame->mFrameObjectPosVector[theObjectPosIdx];
                if (aPosArray[anOffsetNum]->mObjectNum != anObjectPos->mObjectNum)
                    aPosArray[anOffsetNum] = nullptr;
            }

            if (aPosArray[anOffsetNum] == nullptr)
            {
                for (int i = 0; i < (int)aCheckFrame->mFrameObjectPosVector.size(); i++)
                {
                    if (aCheckFrame->mFrameObjectPosVector[i].mObjectNum == anObjectPos->mObjectNum)
                    {
                        aPosArray[anOffsetNum] = &aCheckFrame->mFrameObjectPosVector[i];
                        break;
                    }
                }
            }
        }

        if (aPosArray[1] != nullptr)
        {
            PAObjectPos* aNextObjectPos = aPosArray[1];
            float anInterp = theSpriteInst->mFrameNum - (int)theSpriteInst->mFrameNum;

            SexyVector2 aCurPos = anObjectPos->mTransform.mMatrix * SexyVector2(0.0f, 0.0f);
            SexyVector2 aNextPos = aNextObjectPos->mTransform.mMatrix * SexyVector2(0.0f, 0.0f);

            // Snap instead of blending across a sudden jump
            if (aPosArray[0] != nullptr && aPosArray[2] != nullptr)
            {
                SexyVector2 aPrevPos = aPosArray[0]->mTransform.mMatrix * SexyVector2(0.0f, 0.0f);
                SexyVector2 aLastPos = aPosArray[2]->mTransform.mMatrix * SexyVector2(0.0f, 0.0f);

                SexyVector2 aPrevDelta = aCurPos - aPrevPos;
                SexyVector2 aCurDelta = aNextPos - aCurPos;
                SexyVector2 aNextDelta = aLastPos - aNextPos;

                float aMaxLen = max(aPrevDelta.Magnitude(), aNextDelta.Magnitude());
                float aDiffLen = (aNextDelta - aCurDelta).Magnitude();
                float aThreshold = aPrevDelta.Magnitude() * 0.25f + aMaxLen * 0.5f
                                 + aNextDelta.Magnitude() * 0.25f;

                if (aDiffLen > aThreshold * 4.0f)
                    anInterp = (anInterp >= 0.5f) ? 1.0f : 0.0f;
            }

            aTransform = anObjectPos->mTransform.InterpolateTo(aNextObjectPos->mTransform, anInterp);
            aColor = Color(
                (int)(anObjectPos->mColor.mRed * (1.0f - anInterp)
                    + aNextObjectPos->mColor.mRed * anInterp + 0.5f),
                (int)(anObjectPos->mColor.mGreen * (1.0f - anInterp)
                    + aNextObjectPos->mColor.mGreen * anInterp + 0.5f),
                (int)(anObjectPos->mColor.mBlue * (1.0f - anInterp)
                    + aNextObjectPos->mColor.mBlue * anInterp + 0.5f),
                (int)(anObjectPos->mColor.mAlpha * (1.0f - anInterp)
                    + aNextObjectPos->mColor.mAlpha * anInterp + 0.5f));
        }
        else
        {
            aTransform = anObjectPos->mTransform;
            aColor = anObjectPos->mColor;
        }
    }
    else
    {
        aTransform = anObjectPos->mTransform;
        aColor = anObjectPos->mColor;
    }

    theTransform->mMatrix = anObjectInst->mTransform * aTransform.mMatrix;
    *theColor = aColor;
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
            anImage->mTransform.mMatrix.m00 = aBuffer.ReadLong() / (65536.0 * 20.0);
            anImage->mTransform.mMatrix.m01 = aBuffer.ReadLong() / (65536.0 * 20.0);
            anImage->mTransform.mMatrix.m10 = aBuffer.ReadLong() / (65536.0 * 20.0);
            anImage->mTransform.mMatrix.m11 = aBuffer.ReadLong() / (65536.0 * 20.0);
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

void PopAnim::Load_AddRemap(const std::string& theWildcard, const std::string& theReplacement)
{
    mRemapList.push_back(std::pair<std::string, std::string>(theWildcard, theReplacement));
}

void PopAnim::DrawParticleEffects(Graphics *g, PASpriteInst *theSpriteInst, PATransform *theTransform, const Color &theColor, bool front)
{
    if (theSpriteInst->mParticleEffectVector.size() > 0)
    {
        for (int i = 0; i < (int)theSpriteInst->mParticleEffectVector.size(); i++)
        {
            PAParticleEffect* aParticleEffect = &theSpriteInst->mParticleEffectVector[i];

            if (aParticleEffect->mTransform)
            {
                PIEffect* anEffect = aParticleEffect->mEffect;

                if (aParticleEffect->mAttachEmitter)
                {
                    anEffect->mDrawTransform.LoadIdentity();
                    anEffect->mDrawTransform.Translate((float)-mParticleAttachOffset.mX,
                                                       (float)-mParticleAttachOffset.mY);
                }
                else
                {
                    SexyTransform2D aTransform;
                    aTransform.Translate(anEffect->mWidth * 0.5f, anEffect->mHeight * 0.5f);
                    aTransform = theTransform->mMatrix * aTransform;
                    anEffect->mDrawTransform = aTransform;
                }

                anEffect->mColor = theColor;
            }

            // false draws the effects behind the sprite, true the ones in front
            if (aParticleEffect->mBehind == !front)
                aParticleEffect->mEffect->Draw(g);
        }
    }
}

void PopAnim::DrawSpriteMirrored(Graphics* g, PASpriteInst* theSpriteInst, PATransform* theTransform,
                                 const Color& theColor, bool additive, bool parentFrozen)
{
    DrawParticleEffects(g, theSpriteInst, theTransform, theColor, false);

    PAFrame* aFrame = &theSpriteInst->mDef->mFrames[(unsigned int)theSpriteInst->mFrameNum];

    PATransform aCurTransform;
    Color aCurColor;

    bool frozen = parentFrozen || theSpriteInst->mDelayFrames > 0 || aFrame->mHasStop;

    for (int i = 0; i < (int)aFrame->mFrameObjectPosVector.size(); i++)
    {
        PAObjectPos* anObjectPos = &aFrame->mFrameObjectPosVector[i];

        if (anObjectPos->mIsSprite)
        {
            PASpriteInst* aChild = theSpriteInst->mChildren[anObjectPos->mObjectNum].mSpriteInst;
            aCurColor = aChild->mCurColor;
            aCurTransform = aChild->mCurTransform;
        }
        else
        {
            CalcObjectPos(theSpriteInst, i, frozen, &aCurTransform, &aCurColor);
        }

        PATransform aNewTransform;
        if (theTransform == NULL && mDrawScale != 1.0f)
        {
            PATransform aScale;
            aScale.mMatrix.m00 = mDrawScale;
            aScale.mMatrix.m11 = mDrawScale;
            aNewTransform = aScale.TransformSrc(aCurTransform);
        }
        else if (theTransform != NULL && !anObjectPos->mIsSprite)
        {
            aNewTransform = theTransform->TransformSrc(aCurTransform);
        }
        else
        {
            aNewTransform = aCurTransform;
        }

        Color aColor(
            aCurColor.mRed   * theColor.mRed   / 255,
            aCurColor.mGreen * theColor.mGreen / 255,
            aCurColor.mBlue  * theColor.mBlue  / 255,
            aCurColor.mAlpha * theColor.mAlpha / 255);

        if (aColor.mAlpha == 0)
            continue;

        if (anObjectPos->mIsSprite)
        {
            DrawSpriteMirrored(g, theSpriteInst->mChildren[anObjectPos->mObjectNum].mSpriteInst,
                               &aNewTransform, aColor, anObjectPos->mIsAdditive || additive, frozen);
        }
        else
        {
            PAImage* anImage = &mImageVector[anObjectPos->mResNum];
            PATransform aDrawTrans = aNewTransform.TransformSrc(anImage->mTransform);

            g->SetColorizeImages(true);
            g->SetColor(aColor);
            g->SetDrawMode((additive || anObjectPos->mIsAdditive) ? Graphics::DRAWMODE_ADDITIVE
                                                                  : anImage->mDrawMode);

            DDImage* aDrawImage;
            Rect aSrcRect(0, 0, 0, 0);
            if (anObjectPos->mAnimFrameNum == 0 || anImage->mImages.size() == 1)
            {
                aDrawImage = anImage->mImages[0];
                aSrcRect = aDrawImage->GetCelRect(anObjectPos->mAnimFrameNum);
            }
            else
            {
                aDrawImage = anImage->mImages[anObjectPos->mAnimFrameNum];
                aSrcRect = aDrawImage->GetCelRect(0);
            }

            if (anObjectPos->mHasSrcRect)
                aSrcRect = anObjectPos->mSrcRect;

            if (mImgScale != 1.0f)
            {
                // Scale the matrix but keep the translation
                float aTransX = aDrawTrans.mMatrix.m02;
                float aTransY = aDrawTrans.mMatrix.m12;

                PATransform aScale;
                aScale.mMatrix.m00 = aScale.mMatrix.m11 = (float)(1.0 / mImgScale);
                aDrawTrans = aScale.TransformSrc(aDrawTrans);

                aDrawTrans.mMatrix.m02 = aTransX;
                aDrawTrans.mMatrix.m12 = aTransY;
            }

            if (mDrawScale != 1.0f)
                aDrawTrans.mMatrix.m02 = mAnimRect.mWidth * (1.0 - mDrawScale) + aDrawTrans.mMatrix.m02;

            SexyMatrix3& aMat = aDrawTrans.mMatrix;

            if (aMat.m00 == 1.0f && aMat.m01 == 0.0f && aMat.m10 == 0.0f && aMat.m11 == 1.0f)
            {
                // Translation only
                float aX = (mAnimRect.mWidth - aSrcRect.mWidth) * 0.5
                         - ((aSrcRect.mWidth - mAnimRect.mWidth) * 0.5 + aMat.m02);

                g->DrawImageF(aDrawImage, aX, aMat.m12, aSrcRect);
            }
            else if (mVersion == 1 ||
                     (aMat.m00 == aMat.m11 && aMat.m01 == -aMat.m10 &&
                      fabs(aMat.m00 * aMat.m00 + aMat.m01 * aMat.m01 - 1.0) < 0.01))
            {
                // Pure rotation
                float aRot = atan2f(aMat.m01, aMat.m00);
                float aSin = sinf(-aRot);
                float aCos = cosf(-aRot);

                float aWidth = (float)aSrcRect.mWidth;
                float aHeight = (float)aSrcRect.mHeight;

                float aY = aMat.m12 + aWidth * aSin * 0.5 + aHeight * aCos * 0.5 - aHeight * 0.5;
                float aX = aMat.m02 + aWidth * aCos * 0.5 - aHeight * aSin * 0.5;
                aX = aX - aWidth * 0.5;
                aX = (mAnimRect.mWidth - aSrcRect.mWidth) * 0.5
                   - ((aSrcRect.mWidth - mAnimRect.mWidth) * 0.5 + aX);

                g->DrawImageRotatedF(aDrawImage, aX, aY, -aRot, &aSrcRect);
            }
            else
            {
                // General matrix
                SexyMatrix3 aCenter;
                aCenter.LoadIdentity();
                aCenter.m02 = aSrcRect.mWidth * 0.5f;
                aCenter.m12 = aSrcRect.mHeight * 0.5f;
                aDrawTrans.mMatrix = aDrawTrans.mMatrix * aCenter;

                aDrawTrans.mMatrix.m02 = mAnimRect.mWidth - aDrawTrans.mMatrix.m02;
                aDrawTrans.mMatrix.m01 = -aDrawTrans.mMatrix.m01;
                aDrawTrans.mMatrix.m10 = -aDrawTrans.mMatrix.m10;

                g->DrawImageMatrix(aDrawImage, aDrawTrans.mMatrix, aSrcRect, 0.0f, 0.0f);
            }
        }
    }

    DrawParticleEffects(g, theSpriteInst, theTransform, theColor, true);
    g->SetColorizeImages(false);
    g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
}

void PopAnim::DrawSprite(Graphics *g, PASpriteInst *theSpriteInst, PATransform *theTransform, const Color &theColor, bool additive, bool parentFrozen)
{
    DrawParticleEffects(g, theSpriteInst, theTransform, theColor, false);

    PAFrame* aFrame = &theSpriteInst->mDef->mFrames[(unsigned int)theSpriteInst->mFrameNum];

    PATransform aCurTransform;
    Color aCurColor;

    bool frozen = parentFrozen || theSpriteInst->mDelayFrames > 0 || aFrame->mHasStop;

    for (int i = 0; i < (int)aFrame->mFrameObjectPosVector.size(); i++)
    {
        PAObjectPos* anObjectPos = &aFrame->mFrameObjectPosVector[i];
        PAObjectInst* anObjectInst = &theSpriteInst->mChildren[anObjectPos->mObjectNum];

        if (mListener != nullptr && anObjectInst->mPredrawCallback)
        {
            anObjectInst->mPredrawCallback = mListener->PopAnimObjectPredraw(
                mId, g, theSpriteInst, anObjectInst, theTransform, theColor);
        }

        if (anObjectPos->mIsSprite)
        {
            PASpriteInst* aChild = theSpriteInst->mChildren[anObjectPos->mObjectNum].mSpriteInst;
            aCurColor = aChild->mCurColor;
            aCurTransform = aChild->mCurTransform;
        }
        else
        {
            CalcObjectPos(theSpriteInst, i, frozen, &aCurTransform, &aCurColor);
        }

        PATransform aNewTransform;
        if (theTransform == nullptr && mDrawScale != 1.0f)
        {
            PATransform aScale;
            aScale.mMatrix.m00 = mDrawScale;
            aScale.mMatrix.m11 = mDrawScale;
            aScale.mMatrix = mTransform * aScale.mMatrix;
            aNewTransform = aScale.TransformSrc(aCurTransform);
        }
        else if (theTransform != nullptr && !anObjectPos->mIsSprite)
        {
            aNewTransform = theTransform->TransformSrc(aCurTransform);
        }
        else
        {
            aNewTransform = aCurTransform;
            if (mDrawScale != 1.0f)
            {
                PATransform aScale;
                aScale.mMatrix.m00 = mDrawScale;
                aScale.mMatrix.m11 = mDrawScale;
                aNewTransform.mMatrix = aScale.mMatrix * aNewTransform.mMatrix;
            }
            aNewTransform.mMatrix = mTransform * aNewTransform.mMatrix;
        }

        Color aColor(
            aCurColor.mRed   * theColor.mRed   * anObjectInst->mColorMult.mRed   / 65025,
            aCurColor.mGreen * theColor.mGreen * anObjectInst->mColorMult.mGreen / 65025,
            aCurColor.mBlue  * theColor.mBlue  * anObjectInst->mColorMult.mBlue  / 65025,
            aCurColor.mAlpha * theColor.mAlpha * anObjectInst->mColorMult.mAlpha / 65025);

        // Fully transparent: skips the postdraw callback too
        if (aColor.mAlpha == 0)
            continue;

        if (anObjectPos->mIsSprite)
        {
            DrawSprite(g, theSpriteInst->mChildren[anObjectPos->mObjectNum].mSpriteInst,
                       &aNewTransform, aColor, additive || anObjectPos->mIsAdditive, frozen);
        }
        else
        {
            PAImage* anImage = &mImageVector[anObjectPos->mResNum];
            PATransform aDrawTrans = aNewTransform.TransformSrc(anImage->mTransform);

            g->SetColorizeImages(true);
            g->SetColor(aColor);
            g->SetDrawMode((additive || anObjectPos->mIsAdditive) ? Graphics::DRAWMODE_ADDITIVE
                                                                  : anImage->mDrawMode);
            DDImage* aDrawImage;
            Rect aSrcRect(0, 0, 0, 0);
            if (anObjectPos->mAnimFrameNum == 0 || anImage->mImages.size() == 1)
            {
                aDrawImage = anImage->mImages[0];
                aSrcRect = aDrawImage->GetCelRect(anObjectPos->mAnimFrameNum);
            }
            else
            {
                aDrawImage = anImage->mImages[anObjectPos->mAnimFrameNum];
                aSrcRect = aDrawImage->GetCelRect(0);
            }

            if (anObjectPos->mHasSrcRect)
                aSrcRect = anObjectPos->mSrcRect;

            if (mImgScale != 1.0f)
            {
                // Scale the matrix but keep the translation
                float aTransX = aDrawTrans.mMatrix.m02;
                float aTransY = aDrawTrans.mMatrix.m12;

                PATransform aScale;
                aScale.mMatrix.m00 = aScale.mMatrix.m11 = (float)(1.0 / mImgScale);
                aDrawTrans = aScale.TransformSrc(aDrawTrans);

                aDrawTrans.mMatrix.m02 = aTransX;
                aDrawTrans.mMatrix.m12 = aTransY;
            }

            SexyMatrix3& aMat = aDrawTrans.mMatrix;

            if (fabs(aMat.m00 - 1.0) <= 0.001f && fabs(aMat.m01) <= 0.001f &&
                fabs(aMat.m10) <= 0.001f && fabs(aMat.m11 - 1.0) <= 0.001f)
            {
                // Translation only
                float aFracX = fabs(aMat.m02 - (int)aMat.m02);
                float aFracY = fabs(aMat.m12 - (int)aMat.m12);

                if (aFracX <= SEXYMATH_EPSILON && aFracY <= SEXYMATH_EPSILON)
                {
                    if (mColorizeType)
                        g->SetColor(aColor == Color::White ? Color(0, 255, 0) : Color(128, 255, 0));

                    g->DrawImage(aDrawImage, (int)aMat.m02, (int)aMat.m12, aSrcRect);
                }
                else
                {
                    if (mColorizeType)
                        g->SetColor(aColor == Color::White ? Color(0, 0, 255) : Color(128, 0, 255));

                    g->DrawImageF(aDrawImage, aMat.m02, aMat.m12, aSrcRect);
                }
            }
            else if (mVersion == 1 ||
                     (aMat.m00 == aMat.m11 && aMat.m01 == -aMat.m10 &&
                      fabs(aMat.m00 * aMat.m00 + aMat.m01 * aMat.m01 - 1.0) < 0.01))
            {
                // Pure rotation
                float aRot = atan2f(aMat.m01, aMat.m00);
                float aCos = cosf(-aRot);
                float aSin = sinf(-aRot);

                float aWidth = (float)aSrcRect.mWidth;
                float aHeight = (float)aSrcRect.mHeight;

                float aX = aMat.m02 + aWidth * aCos * 0.5f - aHeight * aSin * 0.5f - aWidth * 0.5f;
                float aY = aMat.m12 + aWidth * aSin * 0.5f + aHeight * aCos * 0.5f - aHeight * 0.5f;

                if (mColorizeType)
                    g->SetColor(aColor == Color::White ? Color(0, 0, 255) : Color(64, 64, 255));

                g->DrawImageRotatedF(aDrawImage, aX, aY, aRot, &aSrcRect);
            }
            else
            {
                // General matrix
                SexyMatrix3 aCenter;
                aCenter.LoadIdentity();
                aCenter.m02 = aSrcRect.mWidth * 0.5f;
                aCenter.m12 = aSrcRect.mHeight * 0.5f;
                aDrawTrans.mMatrix = aDrawTrans.mMatrix * aCenter;

                if (mColorizeType)
                    g->SetColor(Color(255, 0, 0));

                g->DrawImageMatrix(aDrawImage, aDrawTrans.mMatrix, aSrcRect, 0.0f, 0.0f);
            }
        }

        if (mListener != nullptr && anObjectInst->mPostdrawCallback)
        {
            anObjectInst->mPostdrawCallback = mListener->PopAnimObjectPostdraw(
                mId, g, theSpriteInst, anObjectInst, theTransform, theColor);
        }
    }

    DrawParticleEffects(g, theSpriteInst, theTransform, theColor, true);
    g->SetColorizeImages(false);
    g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
}

void PopAnim::Draw(Graphics *g)
{
    if (!mLoaded)
        return;

    if (!SetupSpriteInst())
        return;

    if (mTransDirty)
    {
        UpdateTransforms(mMainSpriteInst, nullptr, mColor, false);
        mTransDirty = false;
    }

    if (mMirror)
        DrawSpriteMirrored(g, mMainSpriteInst, nullptr, mColor, mAdditive, false);
    else
        DrawSprite(g, mMainSpriteInst, nullptr, mColor, mAdditive, false);
}

void PopAnim::Update()
{
    if (!mLoaded)
        return;

    Widget::Update();

    if (!SetupSpriteInst())
        return;

    if (!gSexyApp->mVSyncUpdates)
        UpdateF(1.0f);

    UpdateTransforms(mMainSpriteInst, nullptr, mColor, false);
    mTransDirty = false;

    if (!mPaused)
    {
        UpdateParticles(mMainSpriteInst, nullptr);
        CleanParticles(mMainSpriteInst, false);
    }
}

void PopAnim::UpdateF(float theFrac)
{
    if (!mPaused)
        PopAnim::AnimUpdate(theFrac);
}
