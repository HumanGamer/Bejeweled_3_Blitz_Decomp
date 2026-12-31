#include "PIEffect.h"

#include "AutoCrit.h"
#include "DDImage.h"
#include "PakInterface.h"
#include "PerfTimer.h"
#include "PolyDivide.h"

using namespace Sexy;

static ulong InterpColor(ulong theColor1, ulong theColor2, float theLerp)
{
    if (theLerp == 0.0f)
        return theColor1;

    float t = max(theLerp, 0.0f);
    double anInvT = 1.0 - t;

    double anAlpha = min((theColor2 & 0xFF000000) * t + (theColor1 & 0xFF000000) * anInvT, 4278190080.0);
    double aRed = min((theColor2 & 0x00FF0000) * t + (theColor1 & 0x00FF0000) * anInvT, 16711680.0);
    double aGreen = min((theColor2 & 0x0000FF00) * t + (theColor1 & 0x0000FF00) * anInvT, 65280.0);
    double aBlue = min((theColor2 & 0x000000FF) * t + (theColor1 & 0x000000FF) * anInvT, 255.0);

    return ((ulong)anAlpha & 0xFF000000) | ((ulong)aRed & 0x00FF0000)
        | ((ulong)aGreen & 0x0000FF00) | ((ulong)aBlue & 0x000000FF);
}

int PIInterpolator::GetValueAt(float theTime)
{
    if (mInterpolatorPointVector.size() == 1)
        return mInterpolatorPointVector[0].mValue;

    // theTime is a fraction of the span from the first keyframe to the last
    float aTime = mInterpolatorPointVector.front().mTime
        + (mInterpolatorPointVector.back().mTime - mInterpolatorPointVector.front().mTime) * theTime;

    for (int i = 1; i < (int)mInterpolatorPointVector.size(); i++)
    {
        PIInterpolatorPoint* aPrevPoint = &mInterpolatorPointVector[i - 1];
        PIInterpolatorPoint* aPoint = &mInterpolatorPointVector[i];

        if ((aPrevPoint->mTime <= aTime && aPoint->mTime >= aTime)
            || i == (int)mInterpolatorPointVector.size() - 1)
        {
            float aLerp = min((aTime - aPrevPoint->mTime) / (aPoint->mTime - aPrevPoint->mTime), 1.0);
            return InterpColor(aPrevPoint->mValue, aPoint->mValue, aLerp);
        }
    }

    return 0;
}

int PIInterpolator::GetKeyframeNum(int theIdx)
{
    if (mInterpolatorPointVector.empty())
        return 0;

    return mInterpolatorPointVector[theIdx % mInterpolatorPointVector.size()].mValue;
}

PIValue::PIValue()
{
    mLastTime = -1.0f;
    mLastCurveT = 0.0f;
    mLastCurveTDelta = 0.01f;
}

float PIValue::GetValueAt(float theTime, float theDefault)
{
    if (theTime == mLastTime)
        return mLastValue;

    float aPrevTime = mLastTime;
    mLastTime = theTime;

    if (mValuePointVector.size() == 1)
        return mLastValue = mValuePointVector[0].mValue;

    if (mBezier.mCount > 0)
    {
        float aFirstTime = mValuePointVector.front().mTime;
        float aLastTime = mValuePointVector.back().mTime;

        if (aLastTime > 1.001f)
        {
            float aTolerance = min((aLastTime - aFirstTime) / 1000.0f, 0.1f);

            if (theTime > aFirstTime)
            {
                if (theTime >= aLastTime)
                    return mLastValue = mValuePointVector.back().mValue;

                float aLow = aFirstTime;
                float aHigh = aLastTime;
                float aCurveT = 0.0f;
                double aValue = 0.0;
                bool aBigStep = (theTime - aPrevTime) / (aLastTime - aFirstTime) > 0.05f;
                float aTolScale[4] = { 0.1f, 0.1f, 0.1f, 0.5f };
                float aGuessScale[3] = { 1.0f, 0.75f, 1.25f };

                for (int i = 0; i < 1000; i++)
                {
                    float aCurTolerance = aTolerance;
                    if (i < 4 && !aBigStep)
                        aCurTolerance *= aTolScale[i];

                    if (i >= 3 || mLastCurveTDelta == 0.0f || aBigStep)
                        aCurveT = aLow + (aHigh - aLow) * 0.5f;
                    else
                        aCurveT = mLastCurveT + aGuessScale[i] * mLastCurveTDelta;

                    if (aCurveT >= aLow && aCurveT <= aHigh)
                    {
                        DPoint aPoint = mBezier.Evaluate(aCurveT);
                        aValue = aPoint.mY;

                        float anError = aPoint.mX - theTime;
                        if (fabs(anError) <= aCurTolerance)
                            break;

                        if (anError >= 0.0f)
                            aHigh = aCurveT;
                        else
                            aLow = aCurveT;
                    }
                }

                mLastCurveTDelta = (aCurveT - mLastCurveT) * 0.5f + 0.5f * mLastCurveTDelta;
                mLastCurveT = aCurveT;
                return mLastValue = aValue;
            }
        }
        else
        {
            if (mQuantTable.empty())
                QuantizeCurve();

            float aPos = (theTime - aFirstTime) / (aLastTime - aFirstTime) * 255.0f + 0.5f;
            if (aPos > 0.0f)
            {
                if (aPos < 255.0f)
                {
                    int anIdx = (int)aPos;
                    float aFrac = aPos - anIdx;
                    return mLastValue = aFrac * mQuantTable[anIdx + 1] + (1.0f - aFrac) * mQuantTable[anIdx];
                }
                return mLastValue = mValuePointVector.back().mValue;
            }
        }

        return mLastValue = mValuePointVector.front().mValue;
    }

    for (int i = 1; i < (int)mValuePointVector.size(); i++)
    {
        PIValuePoint* aPrev = &mValuePointVector[i - 1];
        PIValuePoint* aNext = &mValuePointVector[i];

        if ((aPrev->mTime <= theTime && aNext->mTime >= theTime) ||
            i == (int)mValuePointVector.size() - 1)
        {
            float aPct = min((theTime - aPrev->mTime) / ((double)aNext->mTime - aPrev->mTime), 1.0);
            return mLastValue = aPrev->mValue + (aNext->mValue - aPrev->mValue) * aPct;
        }
    }

    return mLastValue = theDefault;
}

void PIValue::QuantizeCurve()
{
    float aFirstTime = mValuePointVector.begin()->mTime;
    float aLastTime = mValuePointVector.back().mTime;

    mQuantTable.clear();
    mQuantTable.resize(256, 0.0f);

    float aCurveT = aFirstTime;
    double aSpan = (double)aLastTime - aFirstTime;
    float aStep = aSpan * 0.00390625 * 0.5;

    bool isFirst = true;
    int aLastPos = 0;
    float aLastValue;
    int i = 0;

    DPoint aPoint = mBezier.Evaluate(aCurveT);
    int aPos = (int)((aPoint.mX - aFirstTime) / aSpan * 255.0 + 0.5);

    do
    {
        if (mValuePointVector[i + 1].mTime > aPoint.mX)
        {
            if (mValuePointVector[i].mTime <= aPoint.mX)
            {
                if (isFirst || aPos <= aLastPos + 1)
                {
                    mQuantTable[aPos] = aPoint.mY;
                }
                else if (aLastPos <= aPos)
                {
                    // Fill the entries the step jumped over
                    float aRange = aPos - aLastPos;
                    for (int j = aLastPos, k = 0; j <= aPos; j++, k++)
                    {
                        float aFrac = (double)k / aRange;
                        mQuantTable[j] = (1.0 - aFrac) * aLastValue + aFrac * aPoint.mY;
                    }
                }

                aLastPos = aPos;
                aLastValue = aPoint.mY;
            }

            isFirst = false;
            aCurveT += aStep;

            aPoint = mBezier.Evaluate(aCurveT);
            aPos = (int)((aPoint.mX - aFirstTime) / aSpan * 255.0 + 0.5);
        }
        else
        {
            i++;
        }
    }
    while (i < (int)mValuePointVector.size() - 1);

    // Write the exact value of each control point into its slot
    for (int i = 0; i < (int)mValuePointVector.size(); i++)
    {
        int aPointPos = (int)(((double)mValuePointVector[i].mTime - aFirstTime) / aSpan * 255.0 + 0.5);
        mQuantTable[aPointPos] = mValuePointVector[i].mValue;
    }
}

int PIValue::GetNextKeyframeIdx(float theTime)
{
    for (int i = 0; i < (int)mValuePointVector.size(); i++)
    {
        if (mValuePointVector[i].mTime >= theTime)
            return i;
    }
    return -1;
}

float PIValue::GetNextKeyframeTime(float theTime)
{
    for (int i = 0; i < (int)mValuePointVector.size(); i++)
    {
        PIValuePoint* aPoint = &mValuePointVector[i];
        if (aPoint->mTime >= theTime)
            return aPoint->mTime;
    }

    return 0.0f;
}

float PIValue::GetLastKeyframe(float theTime)
{
    for (int i = (int)mValuePointVector.size() - 1; i >= 0; i--)
    {
        PIValuePoint* aPoint = &mValuePointVector[i];
        if (aPoint->mTime <= theTime)
            return aPoint->mValue;
    }

    return 0.0f;
}

float PIValue::GetLastKeyframeTime(float theTime)
{
    for (int i = (int)mValuePointVector.size() - 1; i >= 0; i--)
    {
        PIValuePoint* aPoint = &mValuePointVector[i];
        if (aPoint->mTime <= theTime)
            return aPoint->mTime;
    }

    return 0.0f;
}

DPoint PIValue2D::GetValueAt(float theTime)
{
    if (theTime == mLastTime)
        return mLastPoint;
    mLastTime = theTime;

    if (mValuePoint2DVector.size() == 1)
    {
        mLastPoint = mValuePoint2DVector[0].mValue;
    }
    else if (mBezier.mCount > 0)
    {
        mLastPoint = mBezier.Evaluate(theTime);
    }
    else
    {
        for (int i = 1; i < (int)mValuePoint2DVector.size(); i++)
        {
            PIValuePoint2D* aPrev = &mValuePoint2DVector[i - 1];
            PIValuePoint2D* aNext = &mValuePoint2DVector[i];

            if ((aPrev->mTime <= theTime && aNext->mTime >= theTime) ||
                i == (int)mValuePoint2DVector.size() - 1)
            {
                double aPct = min((theTime - aPrev->mTime) / ((double)aNext->mTime - aPrev->mTime), 1.0);
                mLastPoint.mX = aPrev->mValue.mX + (aNext->mValue.mX - aPrev->mValue.mX) * aPct;
                mLastPoint.mY = aPrev->mValue.mY + (aNext->mValue.mY - aPrev->mValue.mY) * aPct;
                return mLastPoint;
            }
        }

        mLastPoint.mX = 0.0;
        mLastPoint.mY = 0.0;
    }

    return mLastPoint;
}

DPoint PIValue2D::GetVelocityAt(float theTime)
{
    if (theTime != mLastVelocityTime)
    {
        mLastVelocityTime = theTime;

        if (mValuePoint2DVector.size() <= 1)
            return DPoint(0, 0);

        if (mBezier.IsInitialized())
        {
            mLastVelocity = mBezier.Velocity(theTime, false); // TODO: Folded bool
        }
        else
        {
            bool found = false;
            for (int i = 1; i < (int)mValuePoint2DVector.size(); i++)
            {
                PIValuePoint2D* aPrevPoint = &mValuePoint2DVector[i - 1];
                PIValuePoint2D* aPoint = &mValuePoint2DVector[i];

                if ((aPrevPoint->mTime <= theTime && aPoint->mTime >= theTime)
                    || i == (int)mValuePoint2DVector.size() - 1)
                {
                    mLastVelocity = aPoint->mValue - aPrevPoint->mValue;
                    found = true;
                    break;
                }
            }

            // Can't be reached, since size() >= 2 here, but the exe has it.
            if (!found)
                mLastVelocity = DPoint(0, 0);
        }
    }

    return mLastVelocity;
}

PILayer::PILayer()
{
    mVisible = true;
    mColor = Color::White;
    mBkgImage = nullptr;
    mBkgTransform.LoadIdentity();
}

PIEmitterInstance *PILayer::GetEmitter(int theId)
{
    if (theId < (int)mEmitterInstanceVector.size())
        return &mEmitterInstanceVector[theId];

    return nullptr;
}

PIEmitterInstance *PILayer::GetEmitter(const std::string &theName)
{
    for (int i = 0; i < (int)mEmitterInstanceVector.size(); i++)
    {
        if (theName.empty() || stricmp(mEmitterInstanceVector[i].mEmitterInstanceDef->mName.c_str(), theName.c_str()) == 0)
            return &mEmitterInstanceVector[i];
    }

    return nullptr;
}

void PILayer::SetVisible(bool theVisible)
{
    mVisible = theVisible;
}

PIEffectDef::PIEffectDef()
{
    mRefCount = 1;
}

PIEffectDef::~PIEffectDef()
{
    for (int i = 0; i < (int)mEmitterVector.size(); i++)
        delete mEmitterVector[i];

    for (int i = 0; i < (int)mTextureVector.size(); i++)
        delete mTextureVector[i];
}

PIParticleGroup::PIParticleGroup()
{
    mIsSuperEmitter = false;
    mWasEmitted = false;
    mHead = nullptr;
    mTail = nullptr;
    mCount = 0;
}

void PIParticleDefInstance::Reset()
{
    mNumberAcc = 0.0f;
    mCurNumberVariation = 0.0f;
    mParticlesEmitted = 0;
    mTicks = 0;
}

PIEmitterInstance::PIEmitterInstance()
{
    mWasActive = false;
    mWithinLifeFrame = true;
    mSuperEmitterGroup.mIsSuperEmitter = true;
    mTransform.LoadIdentity();
    mNumberScale = 1.0f;
    mVisible = true;
}

void PIEmitterInstance::SetVisible(bool theVisible)
{
    mVisible = theVisible;
}

int PIParticleInstance::mCount = 0;

PIParticleInstance::PIParticleInstance()
{
    mPrev = nullptr;
    mNext = nullptr;
    mCount++;

    mTransformScaleFactor = 1.0f;
    mSrcSizeXMult = 1.0f;
    mSrcSizeYMult = 1.0f;
    mImgIdx = 0;
    mParentFreeEmitter = nullptr;
    mHasDrawn = false;
    mBkgColor = 0xFFFFFFFF;
}

PIParticleInstance::~PIParticleInstance()
{
    mCount--;
}

PIEffect::PIEffect()
{
    {
        AutoCrit aCrit(gSexyAppBase->mCritSect);
        gSexyAppBase->mPIEffectSet.insert(this);
    }

    mFrameNum = 0.0f;
    mAutoPadImages = true;
    mAnimSpeed = 1.0f;
    mWantsSRand = true;
    mLoaded = false;
    mFileIdx = 0;
    mFP = nullptr;
    mUpdateCnt = 0;
    mCurNumParticles = 0;
    mCurNumEmitters = 0;
    mLastDrawnPixelCount = 0;
    mFirstFrameNum = 0;
    mLastFrameNum = 0;
    mColor = Color::White;
    mDrawBlockers = true;
    mDebug = false;
    mEmitAfterTimeline = false;
    mDrawTransform.LoadIdentity();
    mEmitterTransform.LoadIdentity();
    mDef = new PIEffectDef();
}

PIEffect::PIEffect(const PIEffect& thePIEffect) :
    mFileChecksum(thePIEffect.mFileChecksum),
    mVersion(thePIEffect.mVersion),
    mSrcFileName(thePIEffect.mSrcFileName),
    mDestFileName(thePIEffect.mDestFileName),
    mStartupState(thePIEffect.mStartupState),
    mNotes(thePIEffect.mNotes),
    mWidth(thePIEffect.mWidth),
    mHeight(thePIEffect.mHeight),
    mBkgColor(thePIEffect.mBkgColor),
    mFramerate(thePIEffect.mFramerate),
    mFirstFrameNum(thePIEffect.mFirstFrameNum),
    mLastFrameNum(thePIEffect.mLastFrameNum),
    mNotesParams(thePIEffect.mNotesParams),
    mError(thePIEffect.mError),
    mLoaded(thePIEffect.mLoaded),
    mAnimSpeed(thePIEffect.mAnimSpeed),
    mColor(thePIEffect.mColor),
    mDebug(thePIEffect.mDebug),
    mDrawBlockers(thePIEffect.mDrawBlockers),
    mEmitAfterTimeline(thePIEffect.mEmitAfterTimeline),
    mRandSeeds(thePIEffect.mRandSeeds),
    mWantsSRand(thePIEffect.mWantsSRand),
    mDrawTransform(thePIEffect.mDrawTransform),
    mEmitterTransform(thePIEffect.mEmitterTransform)
{
    {
        AutoCrit aCrit(gSexyAppBase->mCritSect);
        gSexyAppBase->mPIEffectSet.insert(this);
    }

    mFrameNum = 0.0f;
    mFileIdx = 0;
    mFP = nullptr;
    mUpdateCnt = 0;
    mIsNewFrame = false;
    mHasEmitterTransform = false;
    mHasDrawTransform = false;
    mDrawTransformSimple = false;
    mCurNumParticles = 0;
    mCurNumEmitters = 0;
    mLastDrawnPixelCount = 0;

    mDef = thePIEffect.mDef;
    mDef->mRefCount++;

    mLayerVector.resize(mDef->mLayerDefVector.size());

    for (int i = 0; i < (int)mLayerVector.size(); i++)
    {
        PILayerDef* aLayerDef = &mDef->mLayerDefVector[i];
        PILayer* aLayer = &mLayerVector[i];
        aLayer->mLayerDef = aLayerDef;
        aLayer->mEmitterInstanceVector.resize(aLayerDef->mEmitterInstanceDefVector.size());

        for (int j = 0; j < (int)aLayerDef->mEmitterInstanceDefVector.size(); j++)
        {
            const PIEmitterInstance* aSrcInstance = &thePIEffect.mLayerVector[i].mEmitterInstanceVector[j];
            PIEmitterInstance* anInstance = &aLayer->mEmitterInstanceVector[j];
            PIEmitterInstanceDef* anInstanceDef = &aLayerDef->mEmitterInstanceDefVector[j];
            PIEmitter* anEmitter = mDef->mEmitterVector[anInstanceDef->mEmitterDefIdx];

            anInstance->mEmitterInstanceDef = anInstanceDef;
            anInstance->mTintColor = aSrcInstance->mTintColor;
            anInstance->mParticleDefInstanceVector.resize(anEmitter->mParticleDefVector.size());
            anInstance->mSuperEmitterParticleDefInstanceVector.resize(
                aSrcInstance->mSuperEmitterParticleDefInstanceVector.size());
        }
    }

    ResetAnim();
}

PIEffect::~PIEffect()
{
    {
        AutoCrit aCrit(gSexyAppBase->mCritSect);
        gSexyAppBase->mPIEffectSet.erase(gSexyAppBase->mPIEffectSet.find(this));
    }

    ResetAnim();
    Deref();
}

void PIEffect::Deref()
{
    mDef->mRefCount--;

    if (mDef->mRefCount <= 0)
    {
        delete mDef;
        mDef = nullptr;
    }
}

bool PIEffect::Fail(const std::string &theError)
{
    if (mError.empty())
        mError = theError;

    return false;
}

void PIEffect::Clear()
{
    mError.clear();
    ResetAnim();

    mStringVector.clear();
    mNotesParams.clear();

    mDef->mEmitterVector.clear();
    mDef->mTextureVector.clear();
    mDef->mLayerDefVector.clear();
    mDef->mEmitterRefMap.clear();

    mRandSeeds.clear();

    mVersion = 0;
    mLoaded = false;
}

bool PIEffect::LoadEffect(const std::string& theFileName)
{
    SexyAutoPerf anAutoPerf("PIEffect::LoadIP3");

    if (mDef->mRefCount > 1)
    {
        Deref();
        mDef = new PIEffectDef();
    }

    Clear();

    mVersion = 0;
    mFileChecksum = 0;
    mSrcFileName = theFileName;

    mFP = p_fopen(theFileName.c_str(), "rb");
    mIsPPF = Lower(theFileName).find(".ppf") != std::string::npos;
    mBufPos = 1024;

    if (mFP == nullptr)
        return Fail("Unable to open file: " + theFileName);

    std::string aHeader = ReadString();     // never used

    if (mIsPPF)
        mVersion = ReadInt();

    if (mVersion < 0)
        Fail("PPF version too old");        // loading carries on

    mNotes = ReadString();

    int aTextureCounter = 0;
    int aNumTextures = ReadShort();

    for (int aTexIdx = 0; aTexIdx < aNumTextures; aTexIdx++)
    {
        SexyAutoPerf aTexturePerf("Loading textures");

        ExpectCmd("CMultiTexture");

        PITexture* aTexture = new PITexture();
        aTexture->mName = ReadString();
        aTexture->mNumCels = ReadShort();

        if (mIsPPF)
        {
            short aNumRows = ReadShort();
            aTexture->mPadded = ReadBool();

            std::string aPath = ReadString();
            aTexture->mImageStrip = GetImage(aTexture->mName, aPath);

            if ((DDImage*)aTexture->mImageStrip == nullptr)
            {
                Fail("Unable to load image: " + aPath);
            }
            else
            {
                if (aTexture->mImageStrip->mNumCols == 1 && aTexture->mImageStrip->mNumRows == 1)
                {
                    aTexture->mImageStrip->mNumCols = aTexture->mNumCels;
                    aTexture->mImageStrip->mNumRows = aNumRows;
                }

                SetImageOpts((DDImage*)aTexture->mImageStrip);
            }
        }
        else
        {
            aTexture->mPadded = false;

            for (int aCel = 0; aCel < aTexture->mNumCels; aCel++)
            {
                ExpectCmd("CTexture");

                std::string aCelName = ReadString();    // never used
                ReadInt();
                int aWidth = ReadInt();
                int aHeight = ReadInt();
                int aFormat = ReadInt();
                ReadInt();

                bool isNew = true;
                SharedImageRef anImage = gSexyAppBase->GetSharedImage(
                    "!" + mSrcFileName + ":" + StrFormat("%d", aTextureCounter), "", &isNew);
                aTextureCounter++;

                anImage->Create(aWidth, aHeight);
                SetImageOpts((DDImage*)anImage);

                ulong* aBits = anImage->GetBits();

                for (int aPixel = 0; aPixel < aWidth * aHeight; aPixel++)
                {
                    ulong aColor;

                    if (aFormat == 8)
                    {
                        aColor = (ReadByte() << 24) | 0xFFFFFF;
                    }
                    else
                    {
                        ulong aRaw = ReadInt();
                        aColor = (aRaw & 0xFF00FF00) | ((aRaw & 0xFF) << 16) | ((aRaw >> 16) & 0xFF);
                    }

                    *aBits++ = aColor;
                }

                if (isNew)
                    anImage->BitsChanged();

                aTexture->mImageVector.push_back(anImage);
            }
        }

        mDef->mTextureVector.push_back(aTexture);
    }

    int aNumEmitterTypes = ReadShort();
    mDef->mEmitterVector.resize(aNumEmitterTypes);

    for (int i = 0; i < aNumEmitterTypes; i++)
    {
        mDef->mEmitterVector[i] = new PIEmitter();

        ExpectCmd("CEmitterType");

        if (!mIsPPF)
            mDef->mEmitterRefMap[(int)mStringVector.size()] = i;

        ReadEmitterType(mDef->mEmitterVector[i]);
    }

    std::vector<bool> anEmitterUsed;
    anEmitterUsed.resize(mDef->mEmitterVector.size());

    std::vector<bool> aTextureUsed;
    aTextureUsed.resize(mDef->mTextureVector.size());

    int aNumLayers = ReadShort();
    mLayerVector.resize(aNumLayers);
    mDef->mLayerDefVector.resize(aNumLayers);

    for (int aLayerIdx = 0; aLayerIdx < aNumLayers; aLayerIdx++)
    {
        PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
        PILayer* aLayer = &mLayerVector[aLayerIdx];
        aLayer->mLayerDef = aLayerDef;

        ExpectCmd("CLayer");
        aLayerDef->mName = ReadString();

        int aNumEmitters = ReadShort();
        aLayer->mEmitterInstanceVector.resize(aNumEmitters);
        aLayerDef->mEmitterInstanceDefVector.resize(aNumEmitters);

        for (int anEmitterIdx = 0; anEmitterIdx < aNumEmitters; anEmitterIdx++)
        {
            PIEmitterInstanceDef* aDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterIdx];
            PIEmitterInstance* anInstance = &aLayer->mEmitterInstanceVector[anEmitterIdx];
            anInstance->mEmitterInstanceDef = aDef;

            ExpectCmd("CEmitter");

            for (int i = 0; i < 14; i++)
                ReadInt();

            aDef->mFramesToPreload = ReadInt();
            ReadInt();
            aDef->mName = ReadString();
            aDef->mEmitterGeom = ReadInt();
            ReadInt();
            ReadInt();

            if (ReadBool() && aDef->mEmitterGeom == 2)
                aDef->mEmitterGeom = 4;

            aDef->mEmitIn = ReadBool();
            aDef->mEmitOut = ReadBool();

            // Three 4-byte colour components, read a byte at a time
            ulong aTint = 0xFF000000 | (ReadByte() << 16);
            ReadByte(); ReadByte(); ReadByte();
            aTint |= ReadByte() << 8;
            ReadByte(); ReadByte(); ReadByte();
            aTint |= ReadByte();
            ReadByte(); ReadByte(); ReadByte();
            anInstance->mTintColor = Color::FromInt(aTint);

            ReadInt();
            aDef->mEmitAtPointsNum = ReadInt();
            aDef->mEmitterDefIdx = ReadInt();

            anEmitterUsed[aDef->mEmitterDefIdx] = true;

            PIEmitter* anEmitter = mDef->mEmitterVector[aDef->mEmitterDefIdx];
            anInstance->mParticleDefInstanceVector.resize(anEmitter->mParticleDefVector.size());

            for (int i = 0; i < (int)anEmitter->mParticleDefVector.size(); i++)
                aTextureUsed[anEmitter->mParticleDefVector[i].mTextureIdx] = true;

            ReadValue2D(&aDef->mPosition);

            int aNumPoints = ReadShort();

            for (int i = 0; i < aNumPoints; i++)
            {
                ExpectCmd("CEPoint");
                ReadInt();
                ReadInt();

                PIValue2D aPoint;
                ReadEPoint(&aPoint);
                aDef->mPoints.push_back(aPoint);
            }

            for (int i = 0; i < 17; i++)
                ReadValue(&aDef->mValues[i]);

            aDef->mEmitAtPointsNum2 = ReadInt();
            ReadInt();
            ReadValue(&aDef->mValues[17]);
            ReadInt();
            ReadValue(&aDef->mValues[18]);

            int aNumStrings = ReadShort();
            std::string aMaskPath;

            for (int i = 0; i < aNumStrings; i++)
                aMaskPath = ReadString();

            bool aHasMask = ReadBool();
            std::string aMaskName = ReadString();

            if (aHasMask)
                anInstance->mMaskImage = GetImage(aMaskName, aMaskPath);

            ReadInt();
            ReadInt();
            aDef->mInvertMask = ReadBool();
            ReadInt();
            ReadInt();
            aDef->mIsSuperEmitter = ReadBool();

            int aNumFreeEmitters = ReadShort();

            for (int i = 0; i < aNumFreeEmitters; i++)
            {
                if (!mIsPPF)
                {
                    int aRefIdx = ReadShort();
                    aDef->mFreeEmitterIndices.push_back(mDef->mEmitterRefMap[aRefIdx]);
                    anEmitterUsed[mDef->mEmitterRefMap[aRefIdx]] = true;
                }
                else
                {
                    int anIdx = ReadShort();
                    aDef->mFreeEmitterIndices.push_back(anIdx);
                    anEmitterUsed[anIdx] = true;
                }
            }

            anInstance->mSuperEmitterParticleDefInstanceVector.resize(aNumFreeEmitters);

            ReadInt();
            ReadInt();
            ReadInt();
        }

        int aNumDeflectors = ReadShort();

        for (int i = 0; i < aNumDeflectors; i++)
        {
            PIDeflector aDeflector;

            ExpectCmd("CDeflector");
            aDeflector.mName = ReadString();
            aDeflector.mBounce = ReadFloat();
            aDeflector.mHits = ReadFloat();
            aDeflector.mThickness = ReadFloat();
            aDeflector.mVisible = ReadBool();
            ReadValue2D(&aDeflector.mPos);

            int aNumPoints = ReadShort();

            for (int j = 0; j < aNumPoints; j++)
            {
                ExpectCmd("CEPoint");
                ReadInt();
                ReadInt();

                PIValue2D aPoint;
                ReadEPoint(&aPoint);
                aDeflector.mPoints.push_back(aPoint);
            }

            aDeflector.mCurPoints.resize(aDeflector.mPoints.size());
            ReadValue(&aDeflector.mActive);
            ReadValue(&aDeflector.mAngle);

            aLayerDef->mDeflectorVector.push_back(aDeflector);
        }

        int aNumBlockers = ReadShort();

        for (int i = 0; i < aNumBlockers; i++)
        {
            PIBlocker aBlocker;

            ExpectCmd("CBlocker");
            aBlocker.mName = ReadString();

            for (int j = 0; j < 5; j++)
                ReadInt();

            ReadValue2D(&aBlocker.mPos);

            int aNumPoints = ReadShort();

            for (int j = 0; j < aNumPoints; j++)
            {
                ExpectCmd("CEPoint");
                ReadInt();
                ReadInt();

                PIValue2D aPoint;
                ReadEPoint(&aPoint);
                aBlocker.mPoints.push_back(aPoint);
            }

            ReadValue(&aBlocker.mActive);
            ReadValue(&aBlocker.mAngle);

            aLayerDef->mBlockerVector.push_back(aBlocker);
        }

        ReadValue2D(&aLayerDef->mOffset);
        aLayerDef->mOrigOffset = aLayerDef->mOffset.GetValueAt(0.0f);
        ReadValue(&aLayerDef->mAngle);

        std::string aLayerString = ReadString();    // never used

        for (int i = 0; i < 32; i++)
            ReadByte();

        int aNumStrings = ReadShort();
        std::string aString;

        for (int i = 0; i < aNumStrings; i++)
            aString = ReadString();

        for (int i = 0; i < 36; i++)
            ReadByte();

        int aNumForces = ReadShort();

        for (int i = 0; i < aNumForces; i++)
        {
            ExpectCmd("CForce");

            PIForce aForce;
            aForce.mName = ReadString();
            aForce.mVisible = ReadBool();
            ReadValue2D(&aForce.mPos);
            ReadValue(&aForce.mActive);

            PIValue anUnusedValue;
            ReadValue(&anUnusedValue);

            ReadValue(&aForce.mStrength);
            ReadValue(&aForce.mWidth);
            ReadValue(&aForce.mHeight);
            ReadValue(&aForce.mAngle);
            ReadValue(&aForce.mDirection);

            aLayerDef->mForceVector.push_back(aForce);
        }

        for (int i = 0; i < 28; i++)
            ReadByte();
    }

    // Remove unused emitter types and remap the indices
    std::vector<int> anEmitterRemap;
    anEmitterRemap.resize(mDef->mEmitterVector.size());

    int aNewEmitterIdx = 0;

    for (int i = 0; i < (int)mDef->mEmitterVector.size(); i++)
    {
        if (anEmitterUsed[i])
            anEmitterRemap[i] = aNewEmitterIdx++;
    }

    int anOldEmitterIdx = 0;

    for (int i = 0; i < (int)mDef->mEmitterVector.size(); i++)
    {
        if (!anEmitterUsed[anOldEmitterIdx])
        {
            delete mDef->mEmitterVector[i];
            mDef->mEmitterVector.erase(mDef->mEmitterVector.begin() + i);
            i--;
        }

        anOldEmitterIdx++;
    }

    for (int i = 0; i < (int)mDef->mLayerDefVector.size(); i++)
    {
        PILayerDef* aLayerDef = &mDef->mLayerDefVector[i];

        for (int j = 0; j < (int)aLayerDef->mEmitterInstanceDefVector.size(); j++)
        {
            PIEmitterInstanceDef* aDef = &aLayerDef->mEmitterInstanceDefVector[j];
            aDef->mEmitterDefIdx = anEmitterRemap[aDef->mEmitterDefIdx];

            for (int k = 0; k < (int)aDef->mFreeEmitterIndices.size(); k++)
                aDef->mFreeEmitterIndices[k] = anEmitterRemap[aDef->mFreeEmitterIndices[k]];
        }
    }

    // The same for textures
    std::vector<int> aTextureRemap;
    aTextureRemap.resize(mDef->mTextureVector.size());

    int aNewTextureIdx = 0;

    for (int i = 0; i < (int)mDef->mTextureVector.size(); i++)
    {
        if (aTextureUsed[i])
            aTextureRemap[i] = aNewTextureIdx++;
    }

    int anOldTextureIdx = 0;

    for (int i = 0; i < (int)mDef->mTextureVector.size(); i++)
    {
        if (!aTextureUsed[anOldTextureIdx])
        {
            delete mDef->mTextureVector[i];
            mDef->mTextureVector.erase(mDef->mTextureVector.begin() + i);
            i--;
        }

        anOldTextureIdx++;
    }

    for (int i = 0; i < (int)mDef->mEmitterVector.size(); i++)
    {
        PIEmitter* anEmitter = mDef->mEmitterVector[i];

        for (int j = 0; j < (int)anEmitter->mParticleDefVector.size(); j++)
        {
            PIParticleDef* aParticleDef = &anEmitter->mParticleDefVector[j];
            aParticleDef->mTextureIdx = aTextureRemap[aParticleDef->mTextureIdx];
        }
    }

    ulong aBkgColor = 0xFF000000 | (ReadByte() << 16);
    ReadByte(); ReadByte(); ReadByte();
    aBkgColor |= ReadByte() << 8;
    ReadByte(); ReadByte(); ReadByte();
    aBkgColor |= ReadByte();
    ReadByte(); ReadByte(); ReadByte();
    mBkgColor = Color((int)aBkgColor);

    ReadInt();
    ReadInt();
    mFramerate = ReadShort();
    ReadShort();
    ReadShort();
    ReadShort();
    mWidth = ReadInt();
    mHeight = ReadInt();

    for (int i = 0; i < 5; i++)
        ReadInt();

    mFirstFrameNum = ReadInt();
    mLastFrameNum = ReadInt();

    std::string aFooter = ReadString();     // never used
    ReadByte();
    ReadShort();
    ReadShort();

    if (mIsPPF && mVersion >= 1)
    {
        int aSize = ReadInt();

        if (aSize > 0)
        {
            mStartupState.mData.resize(aSize);
            mStartupState.mDataBitSize = aSize * 8;
            ReadBytes(&mStartupState.mData[0], aSize);
        }
    }
    else
        mStartupState.Clear();

    p_fclose(mFP);

    // "Key: value" lines in the notes
    int aPos = 0;

    while (aPos < (int)mNotes.length())
    {
        std::string aLine;
        int anEnd = mNotes.find('\n', aPos);

        if (anEnd != -1)
        {
            aLine = Trim(mNotes.substr(aPos, anEnd - aPos));
            aPos = anEnd + 1;
        }
        else
        {
            aLine = Trim(mNotes.substr(aPos));
            aPos = mNotes.length();
        }

        if (aLine.length() > 0)
        {
            int aColon = aLine.find(':');

            if (aColon != -1)
            {
                std::string aValue = Trim(aLine.substr(aColon + 1));
                mNotesParams[Upper(aLine.substr(0, aColon))] = aValue;
            }
            else
                mNotesParams[Upper(aLine)] = "";
        }
    }

    // Comma-separated seeds
    std::string aRand = GetNotesParam("Rand", "");
    int aStart = 0;

    while (aStart < (int)aRand.length())
    {
        int aComma = aRand.find(',', aStart);

        if (aComma != -1)
        {
            mRandSeeds.push_back(atoi(Trim(aRand.substr(aStart, aComma - aStart)).c_str()));
            aStart = aComma + 1;
        }
        else
        {
            mRandSeeds.push_back(atoi(Trim(aRand.substr(aStart)).c_str()));
            break;
        }
    }

    mEmitAfterTimeline = GetNotesParam("EmitAfter", "no") != "no";

    if (mError.empty() && !gSexyAppBase->mReloadingResources)
        WriteToCache();

    mLoaded = mError.empty();
    return mLoaded;
}

bool PIEffect::ExpectCmd(const std::string& theExpectedCmd)
{
    if (mIsPPF)
        return true;

    std::string aCmd = ReadStringS();

    if (aCmd == theExpectedCmd)
        return true;

    return Fail("Expected '" + theExpectedCmd + "'");
}

void PIEffect::SetImageOpts(DDImage *theImage)
{
    theImage->SetImageMode(true, true);
    theImage->AddImageFlags(ImageFlag_MinimizeNumSubdivisions | ImageFlag_NoTriRep);
}

void PIEffect::ResetAnim()
{
    mFrameNum = 0.0f;

    for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
    {
        PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
        PILayer* aLayer = &mLayerVector[aLayerIdx];

        for (int anEmitterIdx = 0; anEmitterIdx < (int)aLayer->mEmitterInstanceVector.size(); anEmitterIdx++)
        {
            PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterIdx];
            PIEmitterInstance* anEmitterInstance = &aLayer->mEmitterInstanceVector[anEmitterIdx];

            // Free every super-emitter child and the particles it owns.
            PIFreeEmitterInstance* aFreeEmitter =
                (PIFreeEmitterInstance*)anEmitterInstance->mSuperEmitterGroup.mHead;
            while (aFreeEmitter != nullptr)
            {
                PIFreeEmitterInstance* aNextFreeEmitter = (PIFreeEmitterInstance*)aFreeEmitter->mNext;

                PIParticleInstance* aParticle = aFreeEmitter->mEmitter.mParticleGroup.mHead;
                while (aParticle != nullptr)
                {
                    PIParticleInstance* aNext = aParticle->mNext;
                    mParticlePool.Free(aParticle);
                    aParticle = aNext;
                }

                mFreeEmitterPool.Free(aFreeEmitter);
                aFreeEmitter = aNextFreeEmitter;
            }
            anEmitterInstance->mSuperEmitterGroup.mHead = nullptr;
            anEmitterInstance->mSuperEmitterGroup.mTail = nullptr;
            anEmitterInstance->mSuperEmitterGroup.mCount = 0;

            // Free the emitter's own particles.
            PIParticleInstance* aParticle = anEmitterInstance->mParticleGroup.mHead;
            while (aParticle != nullptr)
            {
                PIParticleInstance* aNext = aParticle->mNext;
                mParticlePool.Free(aParticle);
                aParticle = aNext;
            }
            anEmitterInstance->mParticleGroup.mHead = nullptr;
            anEmitterInstance->mParticleGroup.mTail = nullptr;
            anEmitterInstance->mParticleGroup.mCount = 0;

            for (int i = 0; i < (int)anEmitterInstanceDef->mFreeEmitterIndices.size(); i++)
                anEmitterInstance->mSuperEmitterParticleDefInstanceVector[i].Reset();

            PIEmitter* anEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mEmitterDefIdx];
            for (int i = 0; i < (int)anEmitter->mParticleDefVector.size(); i++)
                anEmitterInstance->mParticleDefInstanceVector[i].Reset();

            anEmitterInstance->mWithinLifeFrame = true;
            anEmitterInstance->mWasActive = false;
        }
    }

    mCurNumEmitters = 0;
    mCurNumParticles = 0;
    mLastDrawnPixelCount = 0;
    mWantsSRand = true;
}

PIEffect *PIEffect::Duplicate()
{
    return new PIEffect(*this);
}

PILayer* PIEffect::GetLayer(int theIndex)
{
    if (theIndex < (int)mDef->mLayerDefVector.size())
        return &mLayerVector[theIndex];

    return nullptr;
}

PILayer* PIEffect::GetLayer(const std::string& theName)
{
    for (int i = 0; i < (int)mDef->mLayerDefVector.size(); i++)
    {
        // An empty name matches the first layer
        if (theName.empty() || stricmp(mDef->mLayerDefVector[i].mName.c_str(), theName.c_str()) == 0)
            return &mLayerVector[i];
    }

    return nullptr;
}

SharedImageRef PIEffect::GetImage(const std::string& theName, const std::string& theFilename)
{
    SexyAutoPerf anAutoPerf("PIEffect::GetImage");

    return gSexyAppBase->GetSharedImage(GetPathFrom(theFilename, GetFileDir(mSrcFileName, true)));
}

std::string PIEffect::GetNotesParam(const std::string& theName, const std::string& theDefault)
{
    std::map<std::string, std::string>::iterator anItr = mNotesParams.find(Upper(theName));
    return (anItr != mNotesParams.end()) ? anItr->second : theDefault;
}

bool PIEffect::IsActive()
{
    for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); ++aLayerIdx)
    {
        PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
        PILayer*    aLayer    = &mLayerVector[aLayerIdx];

        for (int anEmitterIdx = 0; anEmitterIdx < (int)aLayer->mEmitterInstanceVector.size(); ++anEmitterIdx)
        {
            PIEmitterInstanceDef* anInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterIdx];
            PIEmitterInstance*    anInstance    = &aLayer->mEmitterInstanceVector[anEmitterIdx];

            if (anInstance->mVisible
                && (mFrameNum <= anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ACTIVE].GetNextKeyframeTime(mFrameNum)
                    || anInstance->mWithinLifeFrame
                    || anInstance->mSuperEmitterGroup.mHead != nullptr
                    || anInstance->mParticleGroup.mHead != nullptr))
            {
                return true;
            }
        }
    }
    return false;
}

// Segment theA->theB against segment theC->theD.
static bool LineSegmentIntersects(const DPoint& theA, const DPoint& theB, const DPoint& theC, const DPoint& theD,
    float* theT, DPoint* thePoint)
{
    double aDenom = (theB.mX - theA.mX) * (theD.mY - theC.mY) - (theB.mY - theA.mY) * (theD.mX - theC.mX);
    if (aDenom == 0.0)
        return false;

    double aT = ((theD.mX - theC.mX) * (theA.mY - theC.mY) - (theD.mY - theC.mY) * (theA.mX - theC.mX)) / aDenom;
    if (aT < 0.0 || aT > 1.0)
        return false;

    double aU = ((theB.mX - theA.mX) * (theA.mY - theC.mY) - (theB.mY - theA.mY) * (theA.mX - theC.mX)) / aDenom;
    if (aU < 0.0 || aU > 1.0)
        return false;

    if (thePoint != nullptr)
    {
        double aY = theA.mY + (theB.mY - theA.mY) * aT;
        thePoint->mX = theA.mX + (theB.mX - theA.mX) * aT;
        thePoint->mY = aY;
    }
    return true;
}

float PIEffect::GetRandFloat()
{
    return (float)((mRand.Next() % 20000000) / 10000000.0 - 1.0);
}

float PIEffect::GetRandFloatU()
{
    return (float)((mRand.Next() % 10000000) / 10000000.0);
}

float PIEffect::GetRandSign()
{
    if ((mRand.Next() & 1) != 0)
        return -1.0f;
    return 1.0f;
}

float PIEffect::GetVariationScalar()
{
    return GetRandFloat() * GetRandFloat();
}

void PIEffect::LoadParticleDefInstance(const Buffer& theBuffer, PIParticleDefInstance* theParticleDefInstance)
{
    theBuffer.ReadBytes((uchar*)&theParticleDefInstance->mNumberAcc, 4);
    theBuffer.ReadBytes((uchar*)&theParticleDefInstance->mCurNumberVariation, 4);
    theParticleDefInstance->mParticlesEmitted = theBuffer.ReadLong();
    theParticleDefInstance->mTicks = theBuffer.ReadLong();
}

void PIEffect::LoadParticle(const Buffer& theBuffer, PILayer* theLayer, PIParticleInstance* theParticleInstance)
{
    PIParticleInstance* p = theParticleInstance;

    theBuffer.ReadBytes((uchar*)&p->mTicks, 4);
    theBuffer.ReadBytes((uchar*)&p->mLife, 4);
    theBuffer.ReadBytes((uchar*)&p->mLifePct, 4);
    theBuffer.ReadBytes((uchar*)&p->mZoom, 4);
    theBuffer.ReadBytes((uchar*)&p->mPos, sizeof(DPoint));
    theBuffer.ReadBytes((uchar*)&p->mVel, sizeof(DPoint));
    theBuffer.ReadBytes((uchar*)&p->mEmittedPos, sizeof(DPoint));

    if (p->mParticleDef != nullptr && p->mParticleDef->mAttachToEmitter)
    {
        theBuffer.ReadBytes((uchar*)&p->mOrigPos, sizeof(DPoint));
        theBuffer.ReadBytes((uchar*)&p->mOrigEmitterAng, 4);
    }

    theBuffer.ReadBytes((uchar*)&p->mImgAngle, 4);

    int aMask = theBuffer.ReadShort();
    for (int i = 0; i < 9; i++)
    {
        if ((aMask & (1 << i)) != 0)
            theBuffer.ReadBytes((uchar*)&p->mVariationValues[i], 4);
        else
            p->mVariationValues[i] = 0.0f;
    }

    theBuffer.ReadBytes((uchar*)&p->mSrcSizeXMult, 4);
    theBuffer.ReadBytes((uchar*)&p->mSrcSizeYMult, 4);

    if (p->mParticleDef != nullptr && p->mParticleDef->mRandomGradientColor)
        theBuffer.ReadBytes((uchar*)&p->mGradientRand, 4);

    if (p->mParticleDef != nullptr && p->mParticleDef->mAnimStartOnRandomFrame)
        p->mAnimFrameRand = theBuffer.ReadShort();

    if (theLayer->mLayerDef->mDeflectorVector.size() != 0)
        theBuffer.ReadBytes((uchar*)&p->mThicknessHitVariation, 4);

    // The exe overwrites the value it has just loaded
    if (p->mParticleDef != nullptr && p->mParticleDef->mAnimStartOnRandomFrame)
        p->mAnimFrameRand = mRand.Next() & 0x7FFF;
    else
        p->mAnimFrameRand = 0;
}

bool PIEffect::LoadState(const Buffer& theBuffer, bool shortened)
{
    if (!mError.empty())
        return false;

    ResetAnim();

    theBuffer.mReadBitPos = (theBuffer.mReadBitPos + 7) & ~7;
    int aSize = theBuffer.ReadLong();
    int anEndPos = theBuffer.mReadBitPos / 8 + aSize;
    int aVersion = theBuffer.ReadShort();

    if (!shortened)
    {
        std::string aSrcFileName = theBuffer.ReadString();
        if (!mLoaded)
            LoadEffect(aSrcFileName);

        if (theBuffer.ReadLong() != mFileChecksum)
        {
            theBuffer.mReadBitPos = anEndPos * 8;
            return false;
        }
    }

    theBuffer.ReadBytes((uchar*)&mFrameNum, 4);

    if (!shortened)
    {
        mRand.SRand(theBuffer.ReadString());
        mWantsSRand = false;
        mEmitAfterTimeline = theBuffer.ReadBoolean();
        theBuffer.ReadBytes((uchar*)&mEmitterTransform, 36);
        theBuffer.ReadBytes((uchar*)&mDrawTransform, 36);
    }
    else if (aVersion == 0)
    {
        theBuffer.ReadBoolean();
        uchar aDiscard[36];
        theBuffer.ReadBytes(aDiscard, 36);
        theBuffer.ReadBytes(aDiscard, 36);
    }

    if (mFrameNum <= 0.0f)
    {
        theBuffer.mReadBitPos = anEndPos * 8;
        return true;
    }

    for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
    {
        PILayer* aLayer = &mLayerVector[aLayerIdx];
        PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];

        for (int i = 0; i < (int)aLayerDef->mEmitterInstanceDefVector.size(); i++)
        {
            PIEmitterInstance* anInstance = &aLayer->mEmitterInstanceVector[i];
            PIEmitterInstanceDef* anInstanceDef = &aLayerDef->mEmitterInstanceDefVector[i];

            if (theBuffer.ReadBoolean())
                theBuffer.ReadBytes((uchar*)&anInstance->mTransform, 36);

            anInstance->mWasActive = theBuffer.ReadBoolean();
            anInstance->mWithinLifeFrame = theBuffer.ReadBoolean();

            PIEmitter* anEmitter = mDef->mEmitterVector[anInstanceDef->mEmitterDefIdx];

            for (int j = 0; j < (int)anEmitter->mParticleDefVector.size(); j++)
                LoadParticleDefInstance(theBuffer, &anInstance->mParticleDefInstanceVector[j]);

            for (int j = 0; j < (int)anInstanceDef->mFreeEmitterIndices.size(); j++)
                LoadParticleDefInstance(theBuffer, &anInstance->mSuperEmitterParticleDefInstanceVector[j]);

            int aNumFreeEmitters = theBuffer.ReadLong();
            for (int n = 0; n < aNumFreeEmitters; n++)
            {
                PIFreeEmitterInstance* aFreeEmitter = mFreeEmitterPool.Alloc();
                int anIdx = theBuffer.ReadShort();
                PIEmitter* aSrc = mDef->mEmitterVector[anInstanceDef->mFreeEmitterIndices[anIdx]];
                aFreeEmitter->mEmitterSrc = aSrc;
                aFreeEmitter->mParentFreeEmitter = nullptr;
                aFreeEmitter->mParticleDef = nullptr;
                aFreeEmitter->mNum = n;
                LoadParticle(theBuffer, aLayer, aFreeEmitter);

                aFreeEmitter->mEmitter.mParticleDefInstanceVector.resize(aSrc->mParticleDefVector.size());
                for (int j = 0; j < (int)aSrc->mParticleDefVector.size(); j++)
                    LoadParticleDefInstance(theBuffer, &aFreeEmitter->mEmitter.mParticleDefInstanceVector[j]);

                PIParticleGroup* aGroup = &anInstance->mSuperEmitterGroup;
                if (n > 0)
                {
                    aGroup->mTail->mNext = aFreeEmitter;
                    aFreeEmitter->mPrev = aGroup->mTail;
                }
                else
                    aGroup->mHead = aFreeEmitter;
                aGroup->mCount++;
                aGroup->mTail = aFreeEmitter;

                int aNumParticles = theBuffer.ReadLong();
                for (int k = 0; k < aNumParticles; k++)
                {
                    PIParticleInstance* aParticle = mParticlePool.Alloc();
                    aParticle->mParentFreeEmitter = aFreeEmitter;
                    aParticle->mEmitterSrc = aFreeEmitter->mEmitterSrc;
                    int aDefIdx = theBuffer.ReadShort();
                    aParticle->mParticleDef = &aParticle->mEmitterSrc->mParticleDefVector[aDefIdx];
                    aParticle->mNum = k;
                    LoadParticle(theBuffer, aLayer, aParticle);

                    PIParticleGroup* aSubGroup = &aFreeEmitter->mEmitter.mParticleGroup;
                    CalcParticleTransform(aLayer, anInstance, aParticle->mEmitterSrc, aParticle->mParticleDef,
                        aSubGroup, aParticle);

                    if (k > 0)
                    {
                        aSubGroup->mTail->mNext = aParticle;
                        aParticle->mPrev = aSubGroup->mTail;
                    }
                    else
                        aSubGroup->mHead = aParticle;
                    aSubGroup->mCount++;
                    aSubGroup->mTail = aParticle;
                }
            }

            int aNumParticles = theBuffer.ReadLong();
            for (int k = 0; k < aNumParticles; k++)
            {
                PIParticleInstance* aParticle = mParticlePool.Alloc();
                aParticle->mEmitterSrc = anEmitter;
                aParticle->mParentFreeEmitter = nullptr;
                int aDefIdx = theBuffer.ReadShort();
                aParticle->mParticleDef = &aParticle->mEmitterSrc->mParticleDefVector[aDefIdx];
                aParticle->mNum = k;
                LoadParticle(theBuffer, aLayer, aParticle);

                PIParticleGroup* aGroup = &anInstance->mParticleGroup;
                CalcParticleTransform(aLayer, anInstance, aParticle->mEmitterSrc, aParticle->mParticleDef,
                    aGroup, aParticle);

                if (k > 0)
                {
                    aGroup->mTail->mNext = aParticle;
                    aParticle->mPrev = aGroup->mTail;
                }
                else
                    aGroup->mHead = aParticle;
                aGroup->mCount++;
                aGroup->mTail = aParticle;
            }
        }
    }

    return true;
}

DPoint PIEffect::GetEmitterPos(PIEmitterInstance* theEmitterInstance, bool doTransform)
{
    DPoint aPos = theEmitterInstance->mEmitterInstanceDef->mPosition.GetValueAt(mFrameNum);
    if (doTransform)
    {
        aPos = TransformFPoint(theEmitterInstance->mTransform, aPos);
        aPos = TransformFPoint(mEmitterTransform, aPos);
        aPos.mX += theEmitterInstance->mOffset.mX;
        aPos.mY += theEmitterInstance->mOffset.mY;
    }
    return aPos;
}

DPoint PIEffect::GetGeomPos(PIEmitterInstance* theEmitterInstance, PIParticleInstance* theParticleInstance,
    float* theTravelAngle, bool* isMaskedOut)
{
    DPoint aPos(0.0, 0.0);
    PIEmitterInstanceDef* aDef = theEmitterInstance->mEmitterInstanceDef;

    switch (aDef->mEmitterGeom)
    {
    case 1: // line
        {
            if (aDef->mPoints.size() < 2)
                break;

            // Note: these are squared lengths, there is no sqrt in the exe
            int aTotal = 0;
            for (int i = 0; i < (int)aDef->mPoints.size() - 1; i++)
            {
                DPoint aStart = aDef->mPoints[i].GetValueAt(mFrameNum);
                DPoint anEnd = aDef->mPoints[i + 1].GetValueAt(mFrameNum);
                double aDX = anEnd.mX - aStart.mX;
                double aDY = anEnd.mY - aStart.mY;
                float aLen = (float)(aDX * aDX + aDY * aDY);
                aTotal = (int)(aLen + aTotal);
            }

            float aWant;
            if (aDef->mEmitAtPointsNum != 0)
                aWant = (float)((theParticleInstance->mNum % aDef->mEmitAtPointsNum) * aTotal)
                    / (aDef->mEmitAtPointsNum - 1);
            else
                aWant = GetRandFloatU() * aTotal;

            // The exe does not initialise these; a match is always found
            int aSegment = 0;
            float aPct = 0.0f;
            int aCur = 0;
            for (int i = 0; i < (int)aDef->mPoints.size() - 1; i++)
            {
                DPoint aStart = aDef->mPoints[i].GetValueAt(mFrameNum);
                DPoint anEnd = aDef->mPoints[i + 1].GetValueAt(mFrameNum);
                double aDX = anEnd.mX - aStart.mX;
                double aDY = anEnd.mY - aStart.mY;
                float aLen = (float)(aDX * aDX + aDY * aDY);
                if (aWant >= aCur && aWant <= (double)aCur + aLen)
                {
                    aPct = (float)((aWant - (double)aCur) / aLen);
                    aSegment = i;
                    break;
                }
                aCur = (int)((double)aCur + aLen);
            }

            DPoint aStart = aDef->mPoints[aSegment].GetValueAt(mFrameNum);
            DPoint anEnd = aDef->mPoints[aSegment + 1].GetValueAt(mFrameNum);
            DPoint aDir(anEnd.mX - aStart.mX, anEnd.mY - aStart.mY);
            aPos.mX = anEnd.mX * aPct + aStart.mX * (1.0 - aPct);
            aPos.mY = anEnd.mY * aPct + aStart.mY * (1.0 - aPct);

            float aSign = aDef->mEmitIn ? (aDef->mEmitOut ? GetRandSign() : -1.0f) : 1.0f;
            if (theTravelAngle != nullptr)
            {
                float anAngle = (float)(atan2(aDir.mY, aDir.mX) + 1.570795f + aSign * 3.14159f * 0.5);
                *theTravelAngle += anAngle;
            }
        }
        break;

    case 2: // ellipse
        {
            float aXRadius = aDef->mValues[PIEmitterInstanceDef::VALUE_XRADIUS].GetValueAt(mFrameNum, 0.0f);
            float aYRadius = aDef->mValues[PIEmitterInstanceDef::VALUE_YRADIUS].GetValueAt(mFrameNum, 0.0f);

            float anAngle;
            if (aDef->mEmitAtPointsNum != 0)
            {
                anAngle = (theParticleInstance->mNum % aDef->mEmitAtPointsNum) * 3.14159f * 2 / aDef->mEmitAtPointsNum;
                if (anAngle > 3.14159f)
                    anAngle -= 6.28318f;
            }
            else
                anAngle = GetRandFloat() * 3.14159f;

            // Spread the angles more evenly along the longer axis
            if (aYRadius < aXRadius)
            {
                float aPow = (float)(1.0 + (aXRadius / aYRadius - 1.0) * 0.3f);
                if (anAngle < -1.570795f)
                {
                    float aVal = (float)pow((double)((anAngle + 3.14159f) / 1.570795f), (double)aPow);
                    anAngle = (float)(3.14159f + aVal * 3.14159f * 0.5);
                }
                else if (anAngle < 0.0f)
                {
                    float aVal = (float)pow((double)(-anAngle / 1.570795f), (double)aPow);
                    anAngle = (float)(-aVal * 3.14159f * 0.5);
                }
                else if (anAngle < 1.570795f)
                {
                    float aVal = (float)pow((double)(anAngle / 1.570795f), (double)aPow);
                    anAngle = (float)(aVal * 3.14159f * 0.5);
                }
                else
                {
                    float aVal = (float)pow((double)((3.14159f - anAngle) / 1.570795f), (double)aPow);
                    anAngle = (float)(3.14159f - aVal * 3.14159f * 0.5);
                }
            }
            else if (aXRadius < aYRadius)
            {
                float aPow = (float)(1.0 + (aYRadius / aXRadius - 1.0) * 0.3f);
                if (anAngle < -1.570795f)
                {
                    float aVal = (float)pow((double)((-1.570795f - anAngle) / 1.570795f), (double)aPow);
                    anAngle = (float)(-1.570795f - aVal * 3.14159f * 0.5);
                }
                else if (anAngle < 0.0f)
                {
                    float aVal = (float)pow((double)((anAngle + 1.570795f) / 1.570795f), (double)aPow);
                    anAngle = (float)(aVal * 3.14159f * 0.5 - 1.570795f);
                }
                else if (anAngle < 1.570795f)
                {
                    float aVal = (float)pow((double)((1.570795f - anAngle) / 1.570795f), (double)aPow);
                    anAngle = (float)(1.570795f - aVal * 3.14159f * 0.5);
                }
                else
                {
                    float aVal = (float)pow((double)((anAngle - 1.570795f) / 1.570795f), (double)aPow);
                    anAngle = (float)(aVal * 3.14159f * 0.5 + 1.570795f);
                }
            }

            float aCos = (float)cos((double)anAngle);
            float aSin = (float)sin((double)anAngle);
            aPos.mX = aCos * aXRadius;
            aPos.mY = aSin * aYRadius;

            if (theTravelAngle != nullptr)
            {
                float aSign = aDef->mEmitIn ? (aDef->mEmitOut ? GetRandSign() : -1.0f) : 1.0f;
                *theTravelAngle += (float)(aSign * 3.14159f * 0.5 + anAngle);
            }
        }
        break;

    case 4: // circle
        {
            float aRadius = aDef->mValues[PIEmitterInstanceDef::VALUE_XRADIUS].GetValueAt(mFrameNum, 0.0f);

            float anAngle;
            if (aDef->mEmitAtPointsNum != 0)
                anAngle = (theParticleInstance->mNum % aDef->mEmitAtPointsNum) * 3.14159f * 2 / aDef->mEmitAtPointsNum;
            else
                anAngle = GetRandFloat() * 3.14159f;

            float aCos = (float)cos((double)anAngle);
            float aSin = (float)sin((double)anAngle);
            aPos.mX = aCos * aRadius;
            aPos.mY = aSin * aRadius;

            if (theTravelAngle != nullptr)
            {
                float aSign = aDef->mEmitIn ? (aDef->mEmitOut ? GetRandSign() : -1.0f) : 1.0f;
                *theTravelAngle += (float)(aSign * 3.14159f * 0.5 + anAngle);
            }
        }
        break;

    case 3: // area
        {
            float aXRadius = aDef->mValues[PIEmitterInstanceDef::VALUE_XRADIUS].GetValueAt(mFrameNum, 0.0f);
            float aYRadius = aDef->mValues[PIEmitterInstanceDef::VALUE_YRADIUS].GetValueAt(mFrameNum, 0.0f);

            if (aDef->mEmitAtPointsNum != 0)
            {
                int anX = theParticleInstance->mNum % aDef->mEmitAtPointsNum;
                int aY = (theParticleInstance->mNum / aDef->mEmitAtPointsNum) % aDef->mEmitAtPointsNum2;
                if (aDef->mEmitAtPointsNum > 1)
                    aPos.mX = ((double)anX / (aDef->mEmitAtPointsNum - 1) - 0.5) * aXRadius;
                if (aDef->mEmitAtPointsNum2 > 1)
                    aPos.mY = ((double)aY / (aDef->mEmitAtPointsNum2 - 1) - 0.5) * aYRadius;
            }
            else
            {
                float anX = (float)(GetRandFloat() * aXRadius * 0.5);
                double aY = GetRandFloat() * aYRadius * 0.5;
                aPos.mX = anX;
                aPos.mY = aY;
            }

            if ((DDImage*)theEmitterInstance->mMaskImage != nullptr && isMaskedOut != nullptr)
            {
                float aPctX = (float)(aPos.mX / aXRadius + 0.5);
                float aPctY = (float)(aPos.mY / aYRadius + 0.5);
                MemoryImage* anImage = theEmitterInstance->mMaskImage.operator->();
                int aWidth = anImage->mWidth;
                int aHeight = anImage->mHeight;
                int aPixelX = (int)min(aPctX * aWidth, (float)(aWidth - 1));
                int aPixelY = (int)min(aPctY * aHeight, (float)(aHeight - 1));
                ulong* aBits = anImage->GetBits();
                if (((aBits[aPixelY * aWidth + aPixelX] & 0x80000000) == 0) != aDef->mInvertMask)
                    *isMaskedOut = true;
            }
        }
        break;
    }

    DPoint anEmitterPos = GetEmitterPos(theEmitterInstance, false);
    aPos.mX = anEmitterPos.mX + aPos.mX + theEmitterInstance->mOffset.mX;
    aPos.mY = anEmitterPos.mY + aPos.mY + theEmitterInstance->mOffset.mY;
    aPos = TransformFPoint(theEmitterInstance->mTransform, aPos);
    aPos = TransformFPoint(mEmitterTransform, aPos);
    return aPos;
}

void PIEffect::CalcParticleTransform(PILayer* theLayer, PIEmitterInstance* theEmitterInstance, PIEmitter* theEmitter,
    PIParticleDef* theParticleDef, PIParticleGroup* theParticleGroup, PIParticleInstance* theParticleInstance)
{
    PIParticleInstance* p = theParticleInstance;
    PIEmitterInstanceDef* anInstanceDef = theEmitterInstance->mEmitterInstanceDef;
    bool wasEmitted = theParticleGroup->mWasEmitted;

    float aLifePct = p->mLifePct;
    float aFixX = 1.0f;
    float aFixY = 1.0f;
    float aScaleX = 1.0f;
    float aScaleY = 1.0f;
    int aWidth = 0;
    int aHeight = 0;

    if (theParticleDef != nullptr)
    {
        PITexture* aTexture = mDef->mTextureVector[theParticleDef->mTextureIdx];
        if (!aTexture->mImageVector.empty())
        {
            DDImage* anImage = (DDImage*)aTexture->mImageVector[p->mImgIdx];
            aWidth = anImage->mWidth;
            aHeight = anImage->mHeight;
        }
        else
        {
            Rect aRect = ((DDImage*)aTexture->mImageStrip)->GetCelRect(p->mImgIdx);
            aWidth = aRect.mWidth;
            aHeight = aRect.mHeight;
            if (aTexture->mPadded)
            {
                aWidth -= 2;
                aHeight -= 2;
            }
        }

        if (theParticleDef->mSingleParticle)
        {
            float aBaseX = wasEmitted
                ? theEmitter->mValues[PIEmitter::VALUE_SIZE_X].GetValueAt(mFrameNum, 0.0f)
                : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_SIZE_X].GetValueAt(mFrameNum, 0.0f);
            p->mSrcSizeXMult = (theParticleDef->mValues[PIParticleDef::PVALUE_SIZE_X].GetValueAt(mFrameNum, 0.0f)
                + p->mVariationValues[PIParticleInstance::VARIATION_SIZE_X]) * aBaseX;

            float aBaseY = wasEmitted
                ? theEmitter->mValues[PIEmitter::VALUE_SIZE_Y].GetValueAt(mFrameNum, 0.0f)
                : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_SIZE_Y].GetValueAt(mFrameNum, 0.0f);
            p->mSrcSizeYMult = (theParticleDef->mValues[PIParticleDef::PVALUE_SIZE_Y].GetValueAt(mFrameNum, 0.0f)
                + p->mVariationValues[PIParticleInstance::VARIATION_SIZE_Y]) * aBaseY;
        }

        float aSizeX = max(theParticleDef->mValues[PIParticleDef::PVALUE_SIZE_X_OVER_LIFE].GetValueAt(aLifePct, 0.0f)
            * p->mSrcSizeXMult, 0.1f);
        float aSizeY = max(theParticleDef->mValues[PIParticleDef::PVALUE_SIZE_Y_OVER_LIFE].GetValueAt(aLifePct, 0.0f)
            * p->mSrcSizeYMult, 0.1f);

        float aMaxDim = (float)max(aWidth, aHeight);
        aFixX = aMaxDim / aWidth;
        aFixY = aMaxDim / aHeight;
        aScaleX = (float)(aSizeX / aMaxDim * 2.0);
        aScaleY = (float)(aSizeY / aMaxDim * 2.0);
    }

    SexyTransform2D anEmitterRot;
    float anEmitterAng = anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ANGLE].GetValueAt(mFrameNum, 0.0f);
    if (anEmitterAng != 0.0f)
        anEmitterRot.RotateDeg(anEmitterAng);

    PIFreeEmitterInstance* aFreeEmitter = p->mParentFreeEmitter;
    if (aFreeEmitter != nullptr && aFreeEmitter->mImgAngle != 0.0f)
        anEmitterRot.RotateRad(-aFreeEmitter->mImgAngle);

    Transform aTransform;
    if (theParticleDef != nullptr)
    {
        aTransform.Translate((float)-(aFixX * theParticleDef->mRefPointOfs.mX * aWidth),
            (float)-(aFixY * theParticleDef->mRefPointOfs.mY * aHeight));
        if (theParticleDef->mFlipHorz)
            aTransform.Scale(-1.0f, 1.0f);
        if (theParticleDef->mFlipVert)
            aTransform.Scale(1.0f, -1.0f);
    }

    float anArea = aScaleX * aScaleY;
    if (aScaleX != 1.0f || aScaleY != 1.0f)
        aTransform.Scale(aScaleX, aScaleY);

    if (p->mImgAngle != 0.0f)
        aTransform.RotateRad(p->mImgAngle);

    if (theParticleDef != nullptr)
    {
        if (theParticleDef->mAttachToEmitter)
        {
            float anAng;
            if (aFreeEmitter != nullptr)
                anAng = aFreeEmitter->mImgAngle - p->mOrigEmitterAng;
            else
                anAng = DegToRad(anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ANGLE].GetValueAt(mFrameNum, 0.0f));

            anAng *= theParticleDef->mAttachVal;
            if (anAng != 0.0f)
                aTransform.RotateRad(anAng);
        }

        if (theParticleDef->mSingleParticle
            && (!theParticleDef->mAngleKeepAlignedToMotion || theParticleDef->mAttachToEmitter))
        {
            aTransform.RotateDeg(anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ANGLE].GetValueAt(mFrameNum, 0.0f));
        }
    }

    DPoint aPos = p->mPos;
    if (theParticleDef != nullptr && theParticleDef->mAttachToEmitter)
    {
        SexyTransform2D aRot;
        aRot.RotateRad(p->mOrigEmitterAng);
        DPoint aRotated = TransformFPoint(aRot, aPos);
        aRotated = TransformFPoint(anEmitterRot, aRotated);
        aPos.mX = aRotated.mX * theParticleDef->mAttachVal + aPos.mX * (1.0 - theParticleDef->mAttachVal);
        aPos.mY = aRotated.mY * theParticleDef->mAttachVal + aPos.mY * (1.0 - theParticleDef->mAttachVal);
    }
    aTransform.Translate((float)aPos.mX, (float)aPos.mY);

    if (theParticleDef != nullptr && theParticleDef->mSingleParticle)
    {
        float aBase = wasEmitted
            ? theEmitter->mValues[PIEmitter::VALUE_ZOOM].GetValueAt(mFrameNum, 0.0f)
            : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ZOOM].GetValueAt(mFrameNum, 0.0f);
        p->mZoom = theEmitter->mValues[PIEmitter::VALUE_ZOOM].GetValueAt(mFrameNum, 1.0f) * aBase;
    }

    anArea = p->mZoom * p->mZoom * anArea;
    if (p->mZoom != 1.0f)
        aTransform.Scale(p->mZoom, p->mZoom);

    DPoint anEmitPos = p->mEmittedPos;
    if (theParticleDef != nullptr)
    {
        if (theParticleDef->mSingleParticle)
        {
            DPoint anOfs = TransformFPoint(anEmitterRot, p->mOrigPos);
            DPoint anEmitterPos = GetEmitterPos(theEmitterInstance, !wasEmitted);
            anEmitPos.mX = anEmitterPos.mX + anOfs.mX;
            anEmitPos.mY = anEmitterPos.mY + anOfs.mY;
        }
        else if (theParticleDef->mAttachToEmitter && !theParticleGroup->mIsSuperEmitter)
        {
            double aNewX;
            double aNewY;
            if (aFreeEmitter != nullptr)
            {
                aNewX = aFreeEmitter->mLastEmitterPos.mX + aFreeEmitter->mOrigPos.mX + aFreeEmitter->mPos.mX;
                aNewY = aFreeEmitter->mOrigPos.mY + aFreeEmitter->mLastEmitterPos.mY + aFreeEmitter->mPos.mY;
            }
            else
            {
                DPoint anOfs = TransformFPoint(anEmitterRot, p->mOrigPos);
                DPoint anEmitterPos = GetEmitterPos(theEmitterInstance, !wasEmitted);
                aNewX = anEmitterPos.mX + anOfs.mX;
                aNewY = anEmitterPos.mY + anOfs.mY;
            }
            anEmitPos.mX = aNewX * theParticleDef->mAttachVal + anEmitPos.mX * (1.0 - theParticleDef->mAttachVal);
            anEmitPos.mY = aNewY * theParticleDef->mAttachVal + anEmitPos.mY * (1.0 - theParticleDef->mAttachVal);
        }
    }

    p->mLastEmitterPos = anEmitPos;
    aTransform.Translate((float)anEmitPos.mX, (float)anEmitPos.mY);

    PILayerDef* aLayerDef = theLayer->mLayerDef;
    DPoint aLayerPos = aLayerDef->mOffset.GetValueAt(mFrameNum);
    aTransform.Translate((float)(aLayerPos.mX - aLayerDef->mOrigOffset.mX),
        (float)(aLayerPos.mY - aLayerDef->mOrigOffset.mY));

    float aLayerAng = aLayerDef->mAngle.GetValueAt(mFrameNum, 0.0f);
    if (aLayerAng != 0.0f)
        aTransform.RotateDeg(aLayerAng);

    p->mTransformScaleFactor = anArea;
    p->mTransform = aTransform;
}

void PIEffect::UpdateParticleDef(PILayer* theLayer, PIEmitter* theEmitter, PIEmitterInstance* theEmitterInstance,
    PIParticleDef* theParticleDef, PIParticleDefInstance* theParticleDefInstance,
    PIParticleGroup* theParticleGroup, PIFreeEmitterInstance* theFreeEmitter)
{
    SexyAutoPerf anAutoPerf("PIEffect::UpdateParticleDef");

    float aFrameTime = 100.0f / mAnimSpeed;
    PIEmitterInstanceDef* anInstanceDef = theEmitterInstance->mEmitterInstanceDef;

    float aParentLifePct = 0.0f;
    if (theFreeEmitter != nullptr)
        aParentLifePct = theFreeEmitter->mLifePct;

    // theParticleDef is null for a super emitter group; it is only used when the group is not one
    if (theParticleDefInstance->mTicks % 25 == 0 && !theParticleGroup->mIsSuperEmitter)
    {
        if (theParticleDefInstance->mTicks == 0)
        {
            double aVariation = theParticleDef->mValues[PIParticleDef::PVALUE_NUMBER_VARIATION].GetValueAt(mFrameNum, 0.0f);
            theParticleDefInstance->mCurNumberVariation = (float)(GetRandFloat() * 0.5 * aVariation * 0.5);
        }
        else
        {
            double aVariation = theParticleDef->mValues[PIParticleDef::PVALUE_NUMBER_VARIATION].GetValueAt(mFrameNum, 0.0f);
            theParticleDefInstance->mCurNumberVariation = (float)(GetRandFloat() * 0.75 * aVariation * 0.5);
        }
    }
    theParticleDefInstance->mTicks++;

    float aNumber;
    if (theParticleGroup->mIsSuperEmitter)
    {
        float aBase = theParticleGroup->mWasEmitted
            ? theEmitter->mValues[PIEmitter::VALUE_NUMBER].GetValueAt(mFrameNum, 0.0f)
            : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_NUMBER].GetValueAt(mFrameNum, 0.0f);
        aNumber = theEmitter->mValues[PIEmitter::VALUE_F_NUMBER].GetValueAt(mFrameNum, 0.0f) * aBase;
    }
    else
    {
        float aBase = theParticleGroup->mWasEmitted
            ? theEmitter->mValues[PIEmitter::VALUE_NUMBER].GetValueAt(mFrameNum, 0.0f)
            : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_NUMBER].GetValueAt(mFrameNum, 0.0f);
        double aCount = ((double)theParticleDef->mValues[PIParticleDef::PVALUE_NUMBER].GetValueAt(mFrameNum, 0.0f)
            + theParticleDefInstance->mCurNumberVariation) * aBase;
        aNumber = (float)(theEmitter->mValues[PIEmitter::VALUE_F_NUMBER_OVER_LIFE].GetValueAt(aParentLifePct, 1.0f) * aCount);
        if (aNumber < 0.0f)
            aNumber = 0.0f;
        if (theParticleGroup->mWasEmitted && aParentLifePct >= 1.0f)
            aNumber = 0.0f;
    }

    aNumber = theEmitterInstance->mNumberScale * aNumber;

    if (theParticleGroup->mIsSuperEmitter)
    {
        aNumber = aNumber * 30.0f;
    }
    else if (!theParticleGroup->mWasEmitted)
    {
        switch (anInstanceDef->mEmitterGeom)
        {
        case 1: // line
            if (anInstanceDef->mEmitAtPointsNum != 0)
                aNumber = anInstanceDef->mEmitAtPointsNum * aNumber;
            else
            {
                int aLength = 0;
                for (int i = 0; i < (int)anInstanceDef->mPoints.size() - 1; i++)
                {
                    DPoint aStart = anInstanceDef->mPoints[i].GetValueAt(mFrameNum);
                    DPoint anEnd = anInstanceDef->mPoints[i + 1].GetValueAt(mFrameNum);
                    double aDX = anEnd.mX - aStart.mX;
                    double aDY = anEnd.mY - aStart.mY;
                    float aLen = (float)sqrt(aDX * aDX + aDY * aDY);
                    aLength = (int)(aLength + aLen);
                }
                aNumber = (float)(aLength / 35.0) * aNumber;
            }
            break;

        case 2: // ellipse
            {
                float aXRadius = anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_XRADIUS].GetValueAt(mFrameNum, 0.0f);
                float aYRadius = anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_YRADIUS].GetValueAt(mFrameNum, 0.0f);
                if (anInstanceDef->mEmitAtPointsNum != 0)
                    aNumber = anInstanceDef->mEmitAtPointsNum * aNumber;
                else
                {
                    float anAvg = (float)((aXRadius * aXRadius + aYRadius * aYRadius) * 0.5);
                    float aCircumference = sqrtf(anAvg) * 6.28318f;
                    aNumber = (float)(aCircumference / 35.0) * aNumber;
                }
            }
            break;

        case 4: // circle
            {
                float aRadius = anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_XRADIUS].GetValueAt(mFrameNum, 0.0f);
                if (anInstanceDef->mEmitAtPointsNum != 0)
                    aNumber = anInstanceDef->mEmitAtPointsNum * aNumber;
                else
                {
                    float aCircumference = sqrtf(aRadius * aRadius) * 6.28318f;
                    aNumber = (float)(aCircumference / 35.0) * aNumber;
                }
            }
            break;

        case 3: // area
            if (anInstanceDef->mEmitAtPointsNum != 0)
                aNumber = (anInstanceDef->mEmitAtPointsNum2 * anInstanceDef->mEmitAtPointsNum) * aNumber;
            else
            {
                float aXRadius = anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_XRADIUS].GetValueAt(mFrameNum, 0.0f);
                float aYRadius = anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_YRADIUS].GetValueAt(mFrameNum, 0.0f);
                aNumber = (float)((aYRadius * aXRadius / 900.0 * 0.25 + 1.0) * aNumber);
            }
            break;
        }
    }

    theParticleDefInstance->mNumberAcc += aNumber / aFrameTime;

    if (!((anInstanceDef->mIsSuperEmitter || theEmitterInstance->mWasActive) && theEmitterInstance->mWithinLifeFrame))
        theParticleDefInstance->mNumberAcc = 0.0f;

    bool hasPoints = true;
    if (!theParticleGroup->mIsSuperEmitter && theParticleDef->mSingleParticle)
    {
        int aWanted = 1;
        int aGeom = anInstanceDef->mEmitterGeom;
        if (aGeom == 1 || aGeom == 4 || aGeom == 3)
        {
            aWanted = anInstanceDef->mEmitAtPointsNum;
            if (aGeom == 3)
                aWanted = anInstanceDef->mEmitAtPointsNum2 * anInstanceDef->mEmitAtPointsNum;
            if (aWanted == 0)
            {
                hasPoints = false;
                aWanted = 1;
            }
        }

        int aCount = 0;
        for (PIParticleInstance* p = theParticleGroup->mHead; p != nullptr; p = p->mNext)
        {
            if (p->mParticleDef == theParticleDef)
                aCount++;
        }
        theParticleDefInstance->mNumberAcc = (float)(aWanted - aCount);
    }

    while (theParticleDefInstance->mNumberAcc >= 1.0f)
    {
        theParticleDefInstance->mNumberAcc -= 1.0f;

        PIParticleInstance* aParticle;
        if (theParticleGroup->mIsSuperEmitter)
        {
            PIFreeEmitterInstance* aNewEmitter = mFreeEmitterPool.Alloc();
            aNewEmitter->mEmitter.mParticleDefInstanceVector.resize(theEmitter->mParticleDefVector.size());
            aParticle = aNewEmitter;
        }
        else
            aParticle = mParticlePool.Alloc();

        aParticle->mParentFreeEmitter = theFreeEmitter;
        aParticle->mParticleDef = theParticleDef;
        aParticle->mEmitterSrc = theEmitter;
        aParticle->mNum = theParticleDefInstance->mParticlesEmitted++;

        // Launch angle, in degrees
        float aLaunchDeg;
        if (!theParticleGroup->mIsSuperEmitter)
        {
            if (theParticleDef->mUseEmitterAngleAndRange)
            {
                if (theParticleGroup->mWasEmitted)
                {
                    float aRange = theEmitter->mValues[PIEmitter::VALUE_EMISSION_RANGE].GetValueAt(mFrameNum, 0.0f);
                    float aRand = (float)(GetRandFloat() * aRange * 0.5);
                    aLaunchDeg = theEmitter->mValues[PIEmitter::VALUE_EMISSION_ANGLE].GetValueAt(mFrameNum, 0.0f) + aRand;
                }
                else
                {
                    float aBase = anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_EMISSION_ANGLE].GetValueAt(mFrameNum, 0.0f);
                    float aRange = theParticleGroup->mWasEmitted
                        ? theEmitter->mValues[PIEmitter::VALUE_EMISSION_RANGE].GetValueAt(mFrameNum, 0.0f)
                        : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_EMISSION_RANGE].GetValueAt(mFrameNum, 0.0f);
                    aLaunchDeg = (float)(GetRandFloat() * aRange * 0.5 + aBase);
                }
            }
            else
            {
                float aRange = theParticleDef->mValues[PIParticleDef::PVALUE_EMISSION_RANGE].GetValueAt(mFrameNum, 0.0f);
                float aRand = (float)(GetRandFloat() * aRange * 0.5);
                aLaunchDeg = theParticleDef->mValues[PIParticleDef::PVALUE_EMISSION_ANGLE].GetValueAt(mFrameNum, 0.0f) + aRand;
            }
        }
        else
        {
            float aBase = theParticleGroup->mWasEmitted
                ? theEmitter->mValues[PIEmitter::VALUE_EMISSION_ANGLE].GetValueAt(mFrameNum, 0.0f)
                : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_EMISSION_ANGLE].GetValueAt(mFrameNum, 0.0f);
            float aRange = theParticleGroup->mWasEmitted
                ? theEmitter->mValues[PIEmitter::VALUE_EMISSION_RANGE].GetValueAt(mFrameNum, 0.0f)
                : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_EMISSION_RANGE].GetValueAt(mFrameNum, 0.0f);
            aLaunchDeg = (float)(GetRandFloat() * aRange * 0.5 + aBase);
        }

        float aLaunchAng = DegToRad(-aLaunchDeg);
        float anEmitterAng;
        if (theFreeEmitter != nullptr)
            anEmitterAng = theFreeEmitter->mImgAngle;
        else
            anEmitterAng = DegToRad(-anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ANGLE].GetValueAt(mFrameNum, 0.0f));
        aLaunchAng = anEmitterAng + aLaunchAng;
        aParticle->mOrigEmitterAng = anEmitterAng;

        if (theParticleDef != nullptr && theParticleDef->mAnimStartOnRandomFrame)
            aParticle->mAnimFrameRand = mRand.Next() & 0x7FFF;
        else
            aParticle->mAnimFrameRand = 0;

        float aZoomBase = theParticleGroup->mWasEmitted
            ? theEmitter->mValues[PIEmitter::VALUE_ZOOM].GetValueAt(mFrameNum, 0.0f)
            : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ZOOM].GetValueAt(mFrameNum, 0.0f);
        aParticle->mZoom = theEmitter->mValues[PIEmitter::VALUE_ZOOM].GetValueAt(mFrameNum, 1.0f) * aZoomBase;

        float* aVar = aParticle->mVariationValues;
        if (!theParticleGroup->mIsSuperEmitter)
        {
            PIValue* v = theParticleDef->mValues;
            aVar[0] = v[PIParticleDef::PVALUE_LIFE_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[1] = v[PIParticleDef::PVALUE_SIZE_X_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[2] = aVar[1];
            if (theParticleDef != nullptr && !theParticleDef->mLockAspect)
                aVar[2] = v[PIParticleDef::PVALUE_SIZE_Y_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[3] = v[PIParticleDef::PVALUE_VELOCITY_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[4] = v[PIParticleDef::PVALUE_WEIGHT_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[5] = v[PIParticleDef::PVALUE_SPIN_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[6] = v[PIParticleDef::PVALUE_MOTION_RAND_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[7] = v[PIParticleDef::PVALUE_BOUNCE_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();

            float aBaseX = theParticleGroup->mWasEmitted
                ? theEmitter->mValues[PIEmitter::VALUE_SIZE_X].GetValueAt(mFrameNum, 0.0f)
                : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_SIZE_X].GetValueAt(mFrameNum, 0.0f);
            aParticle->mSrcSizeXMult = (v[PIParticleDef::PVALUE_SIZE_X].GetValueAt(mFrameNum, 0.0f) + aVar[1]) * aBaseX;

            float aBaseY = theParticleGroup->mWasEmitted
                ? theEmitter->mValues[PIEmitter::VALUE_SIZE_Y].GetValueAt(mFrameNum, 0.0f)
                : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_SIZE_Y].GetValueAt(mFrameNum, 0.0f);
            aParticle->mSrcSizeYMult = (v[PIParticleDef::PVALUE_SIZE_Y].GetValueAt(mFrameNum, 0.0f) + aVar[2]) * aBaseY;

            if (theParticleGroup->mWasEmitted)
            {
                aParticle->mSrcSizeXMult = (float)((theFreeEmitter->mVariationValues[1] + 1.0)
                    * theEmitter->mValues[PIEmitter::VALUE_F_SIZE_X_OVER_LIFE].GetValueAt(aParentLifePct, 1.0f)
                    * aParticle->mSrcSizeXMult);
                // The exe uses the X curve for Y as well
                aParticle->mSrcSizeYMult = (float)((theFreeEmitter->mVariationValues[2] + 1.0)
                    * theEmitter->mValues[PIEmitter::VALUE_F_SIZE_X_OVER_LIFE].GetValueAt(aParentLifePct, 1.0f)
                    * aParticle->mSrcSizeYMult);
                aParticle->mZoom = (float)((theFreeEmitter->mVariationValues[8] + 1.0)
                    * theEmitter->mValues[PIEmitter::VALUE_F_ZOOM_OVER_LIFE].GetValueAt(aParentLifePct, 1.0f)
                    * aParticle->mZoom);
            }
        }
        else
        {
            PIValue* v = theEmitter->mValues;
            aVar[0] = v[PIEmitter::VALUE_F_LIFE_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[1] = v[PIEmitter::VALUE_F_SIZE_X_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetRandFloat();
            aVar[2] = aVar[1];
            if (theParticleDef != nullptr && !theParticleDef->mLockAspect)
                aVar[2] = v[PIEmitter::VALUE_F_SIZE_Y_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetRandFloat();
            aVar[3] = v[PIEmitter::VALUE_F_VELOCITY_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[4] = v[PIEmitter::VALUE_F_WEIGHT_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[5] = v[PIEmitter::VALUE_F_SPIN_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[6] = v[PIEmitter::VALUE_F_MOTION_RAND_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[7] = v[PIEmitter::VALUE_F_BOUNCE_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
            aVar[8] = v[PIEmitter::VALUE_F_ZOOM_VARIATION].GetValueAt(mFrameNum, 0.0f) * GetVariationScalar();
        }

        aParticle->mGradientRand = GetRandFloatU();
        aParticle->mTicks = 0.0f;
        aParticle->mThicknessHitVariation = GetRandFloat();
        aParticle->mImgAngle = 0.0f;

        float aLifeBase = theParticleGroup->mWasEmitted
            ? theEmitter->mValues[PIEmitter::VALUE_LIFE].GetValueAt(mFrameNum, 0.0f)
            : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_LIFE].GetValueAt(mFrameNum, 0.0f);
        if (theParticleGroup->mIsSuperEmitter)
            aParticle->mLife = (theEmitter->mValues[PIEmitter::VALUE_F_LIFE].GetValueAt(mFrameNum, 0.0f) + aVar[0])
                * 5.0f * aLifeBase;
        else
            aParticle->mLife = (theParticleDef->mValues[PIParticleDef::PVALUE_LIFE].GetValueAt(mFrameNum, 0.0f) + aVar[0])
                * aLifeBase;

        DPoint aGeomOfs(0.0, 0.0);
        if (theParticleGroup->mWasEmitted)
        {
            double aX = theFreeEmitter->mPos.mX + theFreeEmitter->mLastEmitterPos.mX;
            double aY = theFreeEmitter->mPos.mY + theFreeEmitter->mLastEmitterPos.mY;
            aParticle->mEmittedPos.mX = aX;
            aParticle->mLastEmitterPos.mX = aX;
            aParticle->mEmittedPos.mY = aY;
            aParticle->mLastEmitterPos.mY = aY;
        }
        else
        {
            DPoint aPos = GetEmitterPos(theEmitterInstance, true);
            aParticle->mEmittedPos = aPos;
            aParticle->mLastEmitterPos = aPos;

            bool isMaskedOut = false;
            if (hasPoints)
            {
                DPoint aGeomPos = GetGeomPos(theEmitterInstance, aParticle, &aLaunchAng, &isMaskedOut);
                aGeomOfs.mX = aGeomPos.mX - aParticle->mEmittedPos.mX;
                aGeomOfs.mY = aGeomPos.mY - aParticle->mEmittedPos.mY;
                // The exe neither links nor frees the particle here
                if (isMaskedOut)
                    continue;
            }
        }

        float aSin = (float)sin((double)aLaunchAng);
        float aCos = (float)cos((double)aLaunchAng);
        aParticle->mVel.mX = aCos;
        aParticle->mVel.mY = aSin;

        float aVelBase = theParticleGroup->mWasEmitted
            ? theEmitter->mValues[PIEmitter::VALUE_VELOCITY].GetValueAt(mFrameNum, 0.0f)
            : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_VELOCITY].GetValueAt(mFrameNum, 0.0f);
        if (theParticleGroup->mIsSuperEmitter)
        {
            float aSpeed = (theEmitter->mValues[PIEmitter::VALUE_F_VELOCITY].GetValueAt(mFrameNum, 0.0f) + aVar[3])
                * aVelBase;
            aParticle->mVel.mX = aSpeed * aParticle->mVel.mX * 160.0;
            aParticle->mVel.mY = aSpeed * aParticle->mVel.mY * 160.0;
        }
        else
        {
            float aSpeed = (theParticleDef->mValues[PIParticleDef::PVALUE_VELOCITY].GetValueAt(mFrameNum, 0.0f) + aVar[3])
                * aVelBase;
            aParticle->mVel.mX = aSpeed * aParticle->mVel.mX;
            aParticle->mVel.mY = aSpeed * aParticle->mVel.mY;
        }

        if (!theParticleGroup->mIsSuperEmitter)
        {
            if (theParticleDef->mAngleAlignToMotion)
            {
                double aSpeed = sqrt(aParticle->mVel.mX * aParticle->mVel.mX + aParticle->mVel.mY * aParticle->mVel.mY);
                if (aSpeed != 0.0)
                {
                    aParticle->mImgAngle = -aLaunchAng;
                }
                else
                {
                    float aVal = (float)cos(aSpeed);
                    aParticle->mImgAngle = (aVal > 0.0f) ? 0.0f : 3.14159f;

                    if (theParticleDef->mSingleParticle && theParticleDef->mAngleKeepAlignedToMotion
                        && !theParticleDef->mAttachToEmitter)
                    {
                        aParticle->mImgAngle += DegToRad(
                            anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ANGLE].GetValueAt(mFrameNum, 0.0f));
                    }
                }
                aParticle->mImgAngle += DegToRad((float)-theParticleDef->mAngleAlignOffset);
            }
            else if (theParticleDef->mAngleRandomAlign)
            {
                float aDeg = (float)-(GetRandFloat() * theParticleDef->mAngleRange * 0.5 + theParticleDef->mAngleOffset);
                aParticle->mImgAngle = DegToRad(aDeg);
            }
            else
            {
                aParticle->mImgAngle = DegToRad((float)-theParticleDef->mAngleValue);
            }
        }

        aParticle->mOrigPos = aGeomOfs;

        SexyTransform2D anEmitterRot;
        anEmitterRot.RotateDeg(anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ANGLE].GetValueAt(mFrameNum, 0.0f));
        DPoint anOfs = TransformFPoint(anEmitterRot, aGeomOfs);
        aParticle->mEmittedPos.mX += anOfs.mX;
        aParticle->mEmittedPos.mY += anOfs.mY;

        if (theEmitter->mOldestInFront)
        {
            if (theParticleGroup->mHead != nullptr)
                theParticleGroup->mHead->mPrev = aParticle;
            aParticle->mNext = theParticleGroup->mHead;
            if (theParticleGroup->mTail == nullptr)
                theParticleGroup->mTail = aParticle;
            theParticleGroup->mCount++;
            theParticleGroup->mHead = aParticle;
        }
        else
        {
            if (theParticleGroup->mTail != nullptr)
                theParticleGroup->mTail->mNext = aParticle;
            aParticle->mPrev = theParticleGroup->mTail;
            if (theParticleGroup->mHead == nullptr)
                theParticleGroup->mHead = aParticle;
            theParticleGroup->mCount++;
            theParticleGroup->mTail = aParticle;
        }
    }
}

void PIEffect::UpdateParticleGroup(PILayer* theLayer, PIEmitterInstance* theEmitterInstance,
    PIParticleGroup* theParticleGroup)
{
    SexyAutoPerf anAutoPerf("PIEffect::UpdateParticleGroup");

    float aFrameTime = 100.0f / mAnimSpeed;
    PIParticleInstance* aParticle = theParticleGroup->mHead;
    PILayerDef* aLayerDef = theLayer->mLayerDef;
    PIEmitterInstanceDef* anInstanceDef = theEmitterInstance->mEmitterInstanceDef;
    double aTickStep = 1.0 / aFrameTime;

    while (aParticle != nullptr)
    {
        PIEmitter* anEmitter = aParticle->mEmitterSrc;
        PIParticleInstance* aNext = aParticle->mNext;
        PIParticleDef* aDef = aParticle->mParticleDef;
        bool isFirstTick = aParticle->mTicks == 0.0f;

        float aNewTicks = (float)(aParticle->mTicks + aTickStep);
        aParticle->mTicks = aNewTicks;

        float aLifePct;
        if (aDef != nullptr && aDef->mSingleParticle)
        {
            PIValue* anActive = &anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ACTIVE];
            float aKeyTime = anActive->GetNextKeyframeTime(mFrameNum);
            int aKeyIdx = anActive->GetNextKeyframeIdx(mFrameNum);
            if (mFrameNum <= aKeyTime && aKeyIdx == 1)
            {
                float aSpan = max(aKeyTime, 1.0f);
                double aPct = (anInstanceDef->mFramesToPreload + mFrameNum) / aSpan;
                aLifePct = (float)((aPct > 1.0) ? 1.0 : aPct);
            }
            else
                aLifePct = 0.02f;
        }
        else
            aLifePct = aNewTicks / aParticle->mLife;
        aParticle->mLifePct = aLifePct;

        bool isDead = aLifePct >= 1.0f || aParticle->mLife <= 1e-08f;
        if (isDead || (!theEmitterInstance->mWasActive && !anInstanceDef->mIsSuperEmitter))
        {
            bool doRemove;
            if (theParticleGroup->mIsSuperEmitter)
            {
                PIFreeEmitterInstance* aFree = (PIFreeEmitterInstance*)aParticle;
                doRemove = aFree->mEmitter.mParticleGroup.mHead == nullptr;
                if (!doRemove)
                {
                    aParticle = aNext;
                    continue;
                }
            }
            else
            {
                // A single particle survives while its emitter is active
                doRemove = !(aDef->mSingleParticle && theEmitterInstance->mWasActive);
            }

            if (doRemove)
            {
                if (theParticleGroup->mIsSuperEmitter)
                    mFreeEmitterPool.Free((PIFreeEmitterInstance*)aParticle);
                else
                    mParticlePool.Free(aParticle);

                // The exe unlinks after freeing
                if (aParticle->mPrev != nullptr)
                    aParticle->mPrev->mNext = aParticle->mNext;
                if (aParticle->mNext != nullptr)
                    aParticle->mNext->mPrev = aParticle->mPrev;
                if (theParticleGroup->mHead == aParticle)
                    theParticleGroup->mHead = aParticle->mNext;
                if (theParticleGroup->mTail == aParticle)
                    theParticleGroup->mTail = aParticle->mPrev;
                theParticleGroup->mCount--;

                aParticle = aNext;
                continue;
            }
        }

        // Animation frame
        if (aDef != nullptr)
        {
            PITexture* aTexture = mDef->mTextureVector[aDef->mTextureIdx];
            int aFrame;
            if (aDef->mAnimSpeed == -1)
                aFrame = aParticle->mAnimFrameRand;
            else
                aFrame = (int)(mFramerate * aParticle->mTicks / (aDef->mAnimSpeed + 1)) + aParticle->mAnimFrameRand;
            aParticle->mImgIdx = aFrame % aTexture->mNumCels;
        }

        if (!theParticleGroup->mIsSuperEmitter && aDef->mSingleParticle)
        {
            int aGeom = anInstanceDef->mEmitterGeom;
            bool hasPoints = false;
            if (aGeom == 1 || aGeom == 4)
                hasPoints = anInstanceDef->mEmitAtPointsNum != 0;
            else if (aGeom == 3)
                hasPoints = anInstanceDef->mEmitAtPointsNum2 * anInstanceDef->mEmitAtPointsNum != 0;

            if (hasPoints)
            {
                DPoint aGeomPos = GetGeomPos(theEmitterInstance, aParticle, nullptr, nullptr);
                DPoint anEmitterPos = GetEmitterPos(theEmitterInstance, true);
                aParticle->mEmittedPos = anEmitterPos;
                aParticle->mLastEmitterPos = aParticle->mEmittedPos;
                aParticle->mOrigPos.mX = aGeomPos.mX - aParticle->mEmittedPos.mX;
                aParticle->mOrigPos.mY = aGeomPos.mY - aParticle->mEmittedPos.mY;

                SexyTransform2D anEmitterRot;
                anEmitterRot.RotateDeg(anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ANGLE].GetValueAt(mFrameNum, 0.0f));
                // The exe rotates aGeomPos here, not mOrigPos
                DPoint anOfs = TransformFPoint(anEmitterRot, aGeomPos);
                aParticle->mEmittedPos.mX += anOfs.mX;
                aParticle->mEmittedPos.mY += anOfs.mY;
            }

            if (aDef->mAngleKeepAlignedToMotion && !aDef->mAttachToEmitter)
            {
                DPoint aVelocity = anInstanceDef->mPosition.GetVelocityAt(mFrameNum);
                if (sqrt(aVelocity.mX * aVelocity.mX + aVelocity.mY * aVelocity.mY) != 0.0)
                    aParticle->mImgAngle = (float)-atan2(aVelocity.mY, aVelocity.mX);
                else
                    aParticle->mImgAngle = 0.0f;
                aParticle->mImgAngle += DegToRad((float)-aDef->mAngleAlignOffset);
            }

            CalcParticleTransform(theLayer, theEmitterInstance, anEmitter, aDef, theParticleGroup, aParticle);
        }
        else
        {
            bool isSuper = theParticleGroup->mIsSuperEmitter;
            bool wasEmitted = theParticleGroup->mWasEmitted;
            float* aVar = aParticle->mVariationValues;

            if (mIsNewFrame)
            {
                float aRandA = GetRandFloat();
                float aRandX = GetRandFloat() * aRandA;
                float aRandB = GetRandFloat();
                float aRandY = GetRandFloat() * aRandB;

                float aMotionRand;
                if (isSuper)
                {
#define MOTION_RAND_EXPR \
    ((wasEmitted ? anEmitter->mValues[PIEmitter::VALUE_MOTION_RAND].GetValueAt(mFrameNum, 0.0f) \
                 : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_MOTION_RAND].GetValueAt(mFrameNum, 0.0f)) \
     * (anEmitter->mValues[PIEmitter::VALUE_F_MOTION_RAND].GetValueAt(mFrameNum, 0.0f) + aVar[6]) \
     * anEmitter->mValues[PIEmitter::VALUE_F_MOTION_RAND_OVER_LIFE].GetValueAt(aLifePct, 1.0f))
                    aMotionRand = max(0.0f, MOTION_RAND_EXPR) * 30.0f;
#undef MOTION_RAND_EXPR
                }
                else
                {
#define MOTION_RAND_EXPR \
    ((wasEmitted ? anEmitter->mValues[PIEmitter::VALUE_MOTION_RAND].GetValueAt(mFrameNum, 0.0f) \
                 : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_MOTION_RAND].GetValueAt(mFrameNum, 0.0f)) \
     * (aDef->mValues[PIParticleDef::PVALUE_MOTION_RAND].GetValueAt(mFrameNum, 0.0f) + aVar[6]) \
     * aDef->mValues[PIParticleDef::PVALUE_MOTION_RAND_OVER_LIFE].GetValueAt(aLifePct, 0.0f))
                    aMotionRand = max(0.0f, MOTION_RAND_EXPR);
#undef MOTION_RAND_EXPR
                }

                aParticle->mVel.mX += aMotionRand * aRandX;
                aParticle->mVel.mY += aMotionRand * aRandY;
            }

            // Gravity
            float aWeight;
            if (isSuper)
            {
                float aBase = wasEmitted
                    ? anEmitter->mValues[PIEmitter::VALUE_WEIGHT].GetValueAt(mFrameNum, 0.0f)
                    : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_WEIGHT].GetValueAt(mFrameNum, 0.0f);
                float aMult = anEmitter->mValues[PIEmitter::VALUE_F_WEIGHT].GetValueAt(mFrameNum, 0.0f) + aVar[4];
                float anOverLife = anEmitter->mValues[PIEmitter::VALUE_F_WEIGHT_OVER_LIFE].GetValueAt(aLifePct, 1.0f);
                aWeight = (float)((anOverLife - 1.0) * aBase * aMult * 0.5);
            }
            else
            {
                float aBase = wasEmitted
                    ? anEmitter->mValues[PIEmitter::VALUE_WEIGHT].GetValueAt(mFrameNum, 0.0f)
                    : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_WEIGHT].GetValueAt(mFrameNum, 0.0f);
                float aMult = aDef->mValues[PIParticleDef::PVALUE_WEIGHT].GetValueAt(mFrameNum, 0.0f) + aVar[4];
                float anOverLife = aDef->mValues[PIParticleDef::PVALUE_WEIGHT_OVER_LIFE].GetValueAt(aLifePct, 0.0f);
                aWeight = (float)((anOverLife - 1.0) * aBase * aMult);
            }
            aWeight = (float)(aWeight * 100.0 * ((mFramerate - 100.0) * 0.0005f + 1.0));
            aParticle->mVel.mY += aWeight / aFrameTime;

            float aStepX = (float)(aParticle->mVel.mX / aFrameTime);
            float aStepY = (float)(aParticle->mVel.mY / aFrameTime);
            float aVelOverLife = isSuper
                ? anEmitter->mValues[PIEmitter::VALUE_F_VELOCITY_OVER_LIFE].GetValueAt(aLifePct, 1.0f)
                : aDef->mValues[PIParticleDef::PVALUE_VELOCITY_OVER_LIFE].GetValueAt(aLifePct, 0.0f);
            DPoint aMove(aStepX * aVelOverLife, aStepY * aVelOverLife);
            DPoint aCurPos(0.0, 0.0);

            // Deflectors
            if (!isFirstTick && aLayerDef->mDeflectorVector.size() != 0)
            {
                DPoint anOrigin = TransformFPoint(aParticle->mTransform.GetMatrix(), DPoint(0.0, 0.0));
                DPoint aPrevPos = aParticle->mPos;
                aParticle->mPos.mX += aMove.mX;
                aParticle->mPos.mY += aMove.mY;
                CalcParticleTransform(theLayer, theEmitterInstance, anEmitter, aDef, theParticleGroup, aParticle);
                aCurPos = TransformFPoint(aParticle->mTransform.GetMatrix(), DPoint(0.0, 0.0));

                for (int i = 0; i < (int)aLayerDef->mDeflectorVector.size(); i++)
                {
                    PIDeflector* aDeflector = &aLayerDef->mDeflectorVector[i];
                    if (aDeflector->mActive.GetLastKeyframe(mFrameNum) < 0.99f)
                        continue;

                    for (int j = 1; j < (int)aDeflector->mCurPoints.size(); j++)
                    {
                        DPoint aP1(aDeflector->mCurPoints[j - 1].mX - mDrawTransform.m02,
                            aDeflector->mCurPoints[j - 1].mY - mDrawTransform.m12);
                        DPoint aP2(aDeflector->mCurPoints[j].mX - mDrawTransform.m02,
                            aDeflector->mCurPoints[j].mY - mDrawTransform.m12);
                        SexyVector2 aNormal = SexyVector2((float)(aP2.mX - aP1.mX), (float)(aP2.mY - aP1.mY)).Normalize();
                        float aPerpX = -aNormal.y;
                        float aPerpY = aNormal.x;

                        float aThickness = aDeflector->mThickness;
                        float aHitVar = aParticle->mThicknessHitVariation;
                        DPoint aThick(aPerpX * aThickness * aHitVar, aPerpY * aThickness * aHitVar);
                        DPoint aLineStart(aP1.mX + aThick.mX, aP1.mY + aThick.mY);
                        DPoint aLineEnd(aP2.mX + aThick.mX, aP2.mY + aThick.mY);

                        DPoint aHitPos;
                        if (!LineSegmentIntersects(anOrigin, aCurPos, aLineStart, aLineEnd, nullptr, &aHitPos))
                            continue;

                        float aRand = GetRandFloatU();
                        if (!(aDeflector->mHits >= aRand))
                            continue;

                        float aBounce = aDeflector->mBounce;
                        float aBounceBase = wasEmitted
                            ? anEmitter->mValues[PIEmitter::VALUE_BOUNCE].GetValueAt(mFrameNum, 0.0f)
                            : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_BOUNCE].GetValueAt(mFrameNum, 0.0f);
                        if (isSuper)
                        {
                            float aMult = anEmitter->mValues[PIEmitter::VALUE_F_BOUNCE].GetValueAt(mFrameNum, 0.0f) + aVar[7];
                            aBounce = anEmitter->mValues[PIEmitter::VALUE_F_BOUNCE_OVER_LIFE].GetValueAt(aLifePct, 1.0f)
                                * aBounceBase * aMult * aBounce;
                        }
                        else
                        {
                            float aMult = aDef->mValues[PIParticleDef::PVALUE_BOUNCE].GetValueAt(mFrameNum, 0.0f) + aVar[7];
                            aBounce = aDef->mValues[PIParticleDef::PVALUE_BOUNCE_OVER_LIFE].GetValueAt(aLifePct, 0.0f)
                                * aBounceBase * aMult * aBounce;
                        }

                        float aMoveX = (float)aMove.mX;
                        float aMoveY = (float)aMove.mY;
                        float aDot = aMoveX * aPerpX + aMoveY * aPerpY;
                        float aReflectX = aMoveX - aDot * (2.0f * aPerpX);
                        float aReflectY = aMoveY - aDot * (2.0f * aPerpY);

                        float aRatio = fabsf(aReflectY / aReflectX);
                        if (aRatio > 1.0f)
                            aRatio = 1.0f;
                        float aRoot = (float)pow((double)aBounce, 0.5);
                        aReflectY = ((1.0f - aRatio) + aRoot * aRatio) * aReflectY;

                        aParticle->mVel.mX = aReflectX * 100.0;
                        aParticle->mVel.mY = aReflectY * 100.0;
                        if (aBounce > 0.001f)
                            aParticle->mPos = aPrevPos;

                        CalcParticleTransform(theLayer, theEmitterInstance, anEmitter, aDef, theParticleGroup, aParticle);
                        aCurPos = TransformFPoint(aParticle->mTransform.GetMatrix(), DPoint(0.0, 0.0));
                    }
                }
            }
            else
            {
                aParticle->mPos.mX += aMove.mX;
                aParticle->mPos.mY += aMove.mY;
                CalcParticleTransform(theLayer, theEmitterInstance, anEmitter, aDef, theParticleGroup, aParticle);
                if (aLayerDef->mForceVector.size() != 0)
                    aCurPos = TransformFPoint(aParticle->mTransform.GetMatrix(), DPoint(0.0, 0.0));
            }

            // Forces
            for (int i = 0; i < (int)aLayerDef->mForceVector.size(); i++)
            {
                PIForce* aForce = &aLayerDef->mForceVector[i];
                if (aForce->mActive.GetLastKeyframe(mFrameNum) < 0.99f)
                    continue;

                // Point-in-quad test (unrolled in the exe)
                bool isInside = false;
                const DPoint* aPts = aForce->mCurPoints;
                for (int a = 0, b = 3; a < 4; b = a++)
                {
                    if (((aCurPos.mY >= aPts[a].mY && aCurPos.mY < aPts[b].mY)
                        || (aCurPos.mY >= aPts[b].mY && aCurPos.mY < aPts[a].mY))
                        && aCurPos.mX < (aPts[b].mX - aPts[a].mX) * (aCurPos.mY - aPts[a].mY)
                            / (aPts[b].mY - aPts[a].mY) + aPts[a].mX)
                    {
                        isInside = !isInside;
                    }
                }
                if (!isInside)
                    continue;

                float anAngleRad = DegToRad(-aForce->mAngle.GetValueAt(mFrameNum, 0.0f));
                float aDirRad = DegToRad(-aForce->mDirection.GetValueAt(mFrameNum, 0.0f)) + anAngleRad;

                float aFramerate = (float)mFramerate;
                float aBaseScale = (float)(aFramerate * 0.085f / 100.0);
                float aScale = (float)(aBaseScale * ((aFramerate - 100.0) * 0.004f + 1.0));
                float aStrength = aForce->mStrength.GetValueAt(mFrameNum, 0.0f) * aScale;

                float aCos = (float)cos((double)aDirRad);
                aParticle->mVel.mX += aCos * aStrength * 100.0;
                float aSin = (float)sin((double)aDirRad);
                aParticle->mVel.mY += aSin * aStrength * 100.0;
            }

            if (!isSuper && aDef->mAngleAlignToMotion && aDef->mAngleKeepAlignedToMotion)
            {
                float anOfs = DegToRad((float)-aDef->mAngleAlignOffset);
                aParticle->mImgAngle = (float)(anOfs - atan2(aMove.mY, aMove.mX));
            }
        }

        // Colour picked up from the layer's background image
        if (aDef != nullptr)
        {
            bool updateColor = (!aParticle->mHasDrawn && aDef->mGetColorFromLayer) || aDef->mUpdateColorFromLayer;
            bool updateAlpha = (!aParticle->mHasDrawn && aDef->mGetTransparencyFromLayer)
                || aDef->mUpdateTransparencyFromLayer;
            if (updateColor || updateAlpha)
            {
                DPoint aPos = TransformFPoint(aParticle->mTransform.GetMatrix(), DPoint(0.0, 0.0));
                int anX = (int)aPos.mX + theLayer->mBkgImgDrawOfs.mX;
                int aY = (int)aPos.mY + theLayer->mBkgImgDrawOfs.mY;

                uint aColor = 0;
                DDImage* anImage = theLayer->mBkgImage;
                if (anImage != nullptr && anX >= 0 && aY >= 0 && anX < anImage->mWidth && aY < anImage->mHeight)
                    aColor = anImage->GetBits()[aY * anImage->mWidth + anX];

                if (updateColor)
                    aParticle->mBkgColor = (aParticle->mBkgColor & 0xFF000000) | (aColor & 0x00FFFFFF);
                if (updateAlpha)
                    aParticle->mBkgColor = (aParticle->mBkgColor & 0x00FFFFFF) | (aColor & 0xFF000000);
            }
        }

        // Spin
        float aSpinLifePct = aLifePct;
        float* aVar = aParticle->mVariationValues;
        bool wasEmitted = theParticleGroup->mWasEmitted;
        if (theParticleGroup->mIsSuperEmitter)
        {
            float aBase = wasEmitted
                ? anEmitter->mValues[PIEmitter::VALUE_SPIN].GetValueAt(mFrameNum, 0.0f)
                : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_SPIN].GetValueAt(mFrameNum, 0.0f);
            float aMult = anEmitter->mValues[PIEmitter::VALUE_F_SPIN].GetValueAt(mFrameNum, 0.0f) + aVar[5];
            float anOverLife = anEmitter->mValues[PIEmitter::VALUE_F_SPIN_OVER_LIFE].GetValueAt(aSpinLifePct, 1.0f);
            float aDeg = (float)-((anOverLife - 1.0) * aBase * aMult);
            aParticle->mImgAngle += (float)(DegToRad(aDeg) / aFrameTime * 160.0);
        }
        else if (!aDef->mAngleKeepAlignedToMotion)
        {
            // The exe evaluates this once and throws the result away
            aDef->mValues[PIParticleDef::PVALUE_SPIN_OVER_LIFE].GetValueAt(aSpinLifePct, 0.0f);
            float aBase = wasEmitted
                ? anEmitter->mValues[PIEmitter::VALUE_SPIN].GetValueAt(mFrameNum, 0.0f)
                : anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_SPIN].GetValueAt(mFrameNum, 0.0f);
            float aMult = aDef->mValues[PIParticleDef::PVALUE_SPIN].GetValueAt(mFrameNum, 0.0f) + aVar[5];
            float anOverLife = aDef->mValues[PIParticleDef::PVALUE_SPIN_OVER_LIFE].GetValueAt(aSpinLifePct, 0.0f);
            float aDeg = (float)-((anOverLife - 1.0) * aBase * aMult);
            aParticle->mImgAngle += DegToRad(aDeg) / aFrameTime;
        }

        aParticle = aNext;
    }
}

void PIEffect::Update()
{
    SexyAutoPerf anAutoPerf("PIEffect::Update");

    if (!mError.empty())
        return;

    mUpdateCnt++;
    bool isFirstUpdate = mFrameNum == 0.0f;

    if (mWantsSRand)
    {
        if (!mRandSeeds.empty())
            mRand.SRand(mRandSeeds[Rand() % mRandSeeds.size()]);
        else
            mRand.SRand(Rand());
        mWantsSRand = false;
    }

    if (isFirstUpdate && mStartupState.GetDataLen() != 0)
    {
        mStartupState.SeekFront();
        LoadState(mStartupState, true);
        mWantsSRand = false;
        return;
    }

    bool isFirstPass = true;
    while (isFirstPass || mFrameNum < mFirstFrameNum)
    {
        isFirstPass = false;
        mCurNumEmitters = 0;
        mCurNumParticles = 0;

        float aFrameTime = 100.0f / mAnimSpeed;
        int anOldFrame = (int)mFrameNum;
        if (isFirstUpdate)
            mFrameNum += 0.0001f;
        else
            mFrameNum += mFramerate / aFrameTime;
        mIsNewFrame = anOldFrame != (int)mFrameNum;

        for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
        {
            PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
            PILayer* aLayer = &mLayerVector[aLayerIdx];
            if (!aLayer->mVisible)
                continue;

            for (int i = 0; i < (int)aLayerDef->mDeflectorVector.size(); i++)
            {
                PIDeflector* aDeflector = &aLayerDef->mDeflectorVector[i];

                SexyTransform2D aTransform;
                float anAngle = aDeflector->mAngle.GetValueAt(mFrameNum, 0.0f);
                if (anAngle != 0.0f)
                    aTransform.RotateDeg(anAngle);
                DPoint aPos = aDeflector->mPos.GetValueAt(mFrameNum);
                aTransform.Translate((float)aPos.mX, (float)aPos.mY);
                DPoint aLayerPos = aLayerDef->mOffset.GetValueAt(mFrameNum);
                aTransform.Translate((float)aLayerPos.mX, (float)aLayerPos.mY);
                float aLayerAng = aLayerDef->mAngle.GetValueAt(mFrameNum, 0.0f);
                if (aLayerAng != 0.0f)
                    aTransform.RotateDeg(aLayerAng);
                aTransform = mDrawTransform * aTransform;

                for (int j = 0; j < (int)aDeflector->mPoints.size(); j++)
                    aDeflector->mCurPoints[j] = TransformFPoint(aTransform, aDeflector->mPoints[j].GetValueAt(mFrameNum));
            }

            for (int i = 0; i < (int)aLayerDef->mForceVector.size(); i++)
            {
                PIForce* aForce = &aLayerDef->mForceVector[i];

                SexyTransform2D aTransform;
                float aHalfHeight = (float)(aForce->mHeight.GetValueAt(mFrameNum, 0.0f) * 0.5);
                float aHalfWidth = (float)(aForce->mWidth.GetValueAt(mFrameNum, 0.0f) * 0.5);
                aTransform.Scale(aHalfWidth, aHalfHeight);
                float anAngle = aForce->mAngle.GetValueAt(mFrameNum, 0.0f);
                if (anAngle != 0.0f)
                    aTransform.RotateDeg(anAngle);
                DPoint aPos = aForce->mPos.GetValueAt(mFrameNum);
                aTransform.Translate((float)aPos.mX, (float)aPos.mY);
                DPoint aLayerPos = aLayerDef->mOffset.GetValueAt(mFrameNum);
                aTransform.Translate((float)aLayerPos.mX, (float)aLayerPos.mY);
                float aLayerAng = aLayerDef->mAngle.GetValueAt(mFrameNum, 0.0f);
                if (aLayerAng != 0.0f)
                    aTransform.RotateDeg(aLayerAng);
                aTransform = mDrawTransform * aTransform;

                DPoint aCorners[5] = { DPoint(-1, -1), DPoint(1, -1), DPoint(1, 1), DPoint(-1, 1), DPoint(0, 0) };
                for (int j = 0; j < 5; j++)
                    aForce->mCurPoints[j] = TransformFPoint(aTransform, aCorners[j]);
            }

            for (int i = 0; i < (int)aLayer->mEmitterInstanceVector.size(); i++)
            {
                PIEmitterInstanceDef* anInstanceDef = &aLayerDef->mEmitterInstanceDefVector[i];
                PIEmitterInstance* anInstance = &aLayer->mEmitterInstanceVector[i];

                int aNumEmitters = 0;
                int aNumParticles = 0;
                int aCount = 1;

                while (anInstance->mVisible && aCount > 0)
                {
                    aCount--;
                    aNumEmitters = 0;
                    aNumParticles = 0;

                    PIValue* anActive = &anInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ACTIVE];
                    bool isActive;
                    if (anActive->GetLastKeyframe(mFrameNum) > 0.99f)
                    {
                        isActive = true;
                        if (!anInstance->mWasActive)
                            aCount = (int)(anInstanceDef->mFramesToPreload * aFrameTime / mFramerate + aCount);
                    }
                    else
                    {
                        isActive = false;
                        aCount = 0;
                    }
                    anInstance->mWasActive = isActive;

                    float aStartTime = anActive->GetNextKeyframeTime(0.0f);
                    float anEndTime = anActive->GetLastKeyframeTime((float)(mLastFrameNum + 1.0));
                    float anEndValue = anActive->GetLastKeyframe((float)(mLastFrameNum + 1.0));
                    anInstance->mWithinLifeFrame = mFrameNum >= aStartTime
                        && (mFrameNum < anEndTime || anEndValue > 0.99f)
                        && (mEmitAfterTimeline || mFrameNum < mLastFrameNum);

                    if (isActive || (anInstanceDef->mIsSuperEmitter && anInstance->mWithinLifeFrame))
                        aNumEmitters = 1;

                    if (anInstanceDef->mIsSuperEmitter)
                    {
                        for (int j = 0; j < (int)anInstanceDef->mFreeEmitterIndices.size(); j++)
                        {
                            PIEmitter* anEmitter = mDef->mEmitterVector[anInstanceDef->mFreeEmitterIndices[j]];
                            UpdateParticleDef(aLayer, anEmitter, anInstance, nullptr,
                                &anInstance->mSuperEmitterParticleDefInstanceVector[j],
                                &anInstance->mSuperEmitterGroup, nullptr);
                        }
                        UpdateParticleGroup(aLayer, anInstance, &anInstance->mSuperEmitterGroup);

                        PIParticleInstance* aParticle = anInstance->mSuperEmitterGroup.mHead;
                        while (aParticle != nullptr)
                        {
                            PIFreeEmitterInstance* aFreeEmitter = (PIFreeEmitterInstance*)aParticle;
                            PIParticleInstance* aNext = aParticle->mNext;
                            PIEmitter* anEmitter = aFreeEmitter->mEmitterSrc;

                            for (int j = 0; j < (int)anEmitter->mParticleDefVector.size(); j++)
                            {
                                UpdateParticleDef(aLayer, anEmitter, anInstance, &anEmitter->mParticleDefVector[j],
                                    &aFreeEmitter->mEmitter.mParticleDefInstanceVector[j],
                                    &aFreeEmitter->mEmitter.mParticleGroup, aFreeEmitter);
                            }
                            UpdateParticleGroup(aLayer, anInstance, &aFreeEmitter->mEmitter.mParticleGroup);

                            aNumParticles += aFreeEmitter->mEmitter.mParticleGroup.mCount;
                            aNumEmitters++;
                            aParticle = aNext;
                        }
                    }
                    else
                    {
                        PIEmitter* anEmitter = mDef->mEmitterVector[anInstanceDef->mEmitterDefIdx];
                        for (int j = 0; j < (int)anEmitter->mParticleDefVector.size(); j++)
                        {
                            UpdateParticleDef(aLayer, anEmitter, anInstance, &anEmitter->mParticleDefVector[j],
                                &anInstance->mParticleDefInstanceVector[j], &anInstance->mParticleGroup, nullptr);
                        }
                        UpdateParticleGroup(aLayer, anInstance, &anInstance->mParticleGroup);
                        aNumParticles = anInstance->mParticleGroup.mCount;
                    }
                }

                mCurNumEmitters += aNumEmitters;
                mCurNumParticles += aNumParticles;
            }
        }

        isFirstUpdate = false;
    }
}

void PIEffect::Draw(Graphics *g)
{
    SexyAutoPerf anAutoPerf("PIEffect::Draw");

    mLastDrawnPixelCount = 0;

    for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
    {
        PILayer* aLayer = &mLayerVector[aLayerIdx];
        if (aLayer->mVisible)
            DrawLayer(g, aLayer);
    }

    if (mDebug)
    {
        g->PushState();
        g->SetColor(Color::Black);
        g->FillRect(-4, -4, 8, 8);
        g->SetColor(Color::White);
        g->FillRect(-3, -3, 6, 6);
        g->PopState();
    }

    mLastDrawnPixelCount = (int)(GetMatrixScale(mDrawTransform) * mLastDrawnPixelCount);
}

void PIEffect::DrawLayer(Graphics* g, PILayer* theLayer)
{
    g->PushState();
    g->SetColorizeImages(true);

    PILayerDef* aLayerDef = theLayer->mLayerDef;

    // Particles
    for (int anEmitterIdx = 0; anEmitterIdx < (int)theLayer->mEmitterInstanceVector.size(); anEmitterIdx++)
    {
        PIEmitterInstanceDef* anInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterIdx];
        PIEmitterInstance* anInstance = &theLayer->mEmitterInstanceVector[anEmitterIdx];

        if (!anInstance->mVisible)
            continue;

        for (int aPass = 0; aPass < 2; aPass++)
        {
            if (anInstanceDef->mIsSuperEmitter)
            {
                for (int i = 0; i < (int)anInstanceDef->mFreeEmitterIndices.size(); i++)
                {
                    // Looked up and never used
                    PIEmitter* anEmitter = mDef->mEmitterVector[anInstanceDef->mFreeEmitterIndices[i]];

                    PIFreeEmitterInstance* aFreeEmitter =
                        (PIFreeEmitterInstance*)anInstance->mSuperEmitterGroup.mHead;
                    while (aFreeEmitter != nullptr)
                    {
                        DrawParticleGroup(g, theLayer, anInstance, &aFreeEmitter->mEmitter.mParticleGroup, aPass == 0);

                        if (mDebug)
                        {
                            g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
                            DPoint aPos = TransformFPoint(aFreeEmitter->mTransform.GetMatrix(), DPoint(0, 0));
                            g->SetColor(Color::Black);
                            g->DrawRect((int)(aPos.mX - 3.0), (int)(aPos.mY - 3.0), 3, 3);
                            g->SetColor(Color::White);
                            g->DrawRect((int)(aPos.mX - 2.0), (int)(aPos.mY - 2.0), 3, 3);
                        }

                        aFreeEmitter = (PIFreeEmitterInstance*)aFreeEmitter->mNext;
                    }
                }
            }
            else
            {
                // Looked up and never used
                PIEmitter* anEmitter = mDef->mEmitterVector[anInstanceDef->mEmitterDefIdx];

                DrawParticleGroup(g, theLayer, anInstance, &anInstance->mParticleGroup, aPass == 0);
            }
        }
    }

    g->SetDrawMode(Graphics::DRAWMODE_NORMAL);

    // Blockers
    for (int aBlockerIdx = 0; aBlockerIdx < (int)aLayerDef->mBlockerVector.size(); aBlockerIdx++)
    {
        PIBlocker* aBlocker = &aLayerDef->mBlockerVector[aBlockerIdx];
        bool isActive = aBlocker->mActive.GetLastKeyframe(mFrameNum) > 0.99f;

        if (mDebug || isActive)
        {
            SexyTransform2D aTransform;

            float anAngle = aBlocker->mAngle.GetValueAt(mFrameNum, 0.0f);
            if (anAngle != 0.0f)
                aTransform.RotateDeg(anAngle);

            DPoint aPos = aBlocker->mPos.GetValueAt(mFrameNum);
            aTransform.Translate((float)aPos.mX, (float)aPos.mY);

            DPoint aLayerPos = aLayerDef->mOffset.GetValueAt(mFrameNum);
            aTransform.Translate((float)aLayerPos.mX, (float)aLayerPos.mY);

            float aLayerAngle = aLayerDef->mAngle.GetValueAt(mFrameNum, 0.0f);
            if (aLayerAngle != 0.0f)
                aTransform.RotateDeg(aLayerAngle);

            aTransform = mDrawTransform * aTransform;

            DPoint aPoints[512];
            int aNumPoints = min((int)aBlocker->mPoints.size(), 512);
            for (int i = 0; i < aNumPoints; i++)
                aPoints[i] = TransformFPoint(aTransform, aBlocker->mPoints[i].GetValueAt(mFrameNum));

            DPoint aTris[256][3];
            int aNumTris = 0;
            DividePoly(aPoints, aNumPoints, aTris, 256, &aNumTris);

            if (isActive)
            {
                for (int aTri = 0; aTri < aNumTris; aTri++)
                {
                    if (theLayer->mBkgImage != nullptr)
                    {
                        SexyVertex2D aVerts[3];
                        for (int i = 0; i < 3; i++)
                        {
                            DPoint& aPt = aTris[aTri][i];
                            aVerts[i] = SexyVertex2D((float)aPt.mX, (float)aPt.mY,
                                (float)((aPt.mX + theLayer->mBkgImgDrawOfs.mX) / theLayer->mBkgImage->mWidth),
                                (float)((aPt.mY + theLayer->mBkgImgDrawOfs.mY) / theLayer->mBkgImage->mHeight));
                        }
                        g->SetColor(Color::White);
                        g->DrawTriangleTex(theLayer->mBkgImage, aVerts[0], aVerts[1], aVerts[2]);
                    }
                    else
                    {
                        Point aVerts[3];
                        for (int i = 0; i < 3; i++)
                            aVerts[i] = Point((int)aTris[aTri][i].mX, (int)aTris[aTri][i].mY);
                        g->SetColor(mBkgColor);
                        g->PolyFill(aVerts, 3, true);
                    }
                }
            }

            if (mDebug)
            {
                g->SetColor(isActive ? Color(0, 255, 255) : Color(0, 64, 64));
                for (int i = 0; i < aNumPoints; i++)
                {
                    DPoint& a = aPoints[i];
                    DPoint& b = aPoints[(i + 1) % aNumPoints];
                    g->DrawLine((int)a.mX, (int)a.mY, (int)b.mX, (int)b.mY);
                }
            }
        }
    }

    // Deflectors
    for (int aDeflectorIdx = 0; aDeflectorIdx < (int)aLayerDef->mDeflectorVector.size(); aDeflectorIdx++)
    {
        PIDeflector* aDeflector = &aLayerDef->mDeflectorVector[aDeflectorIdx];
        bool isActive = aDeflector->mActive.GetLastKeyframe(mFrameNum) > 0.99f;

        if ((aDeflector->mVisible && isActive) || mDebug)
        {
            g->SetColor(isActive ? Color(255, 0, 0) : Color(64, 0, 0));

            for (int i = 1; i < (int)aDeflector->mCurPoints.size(); i++)
            {
                DPoint aPrev = aDeflector->mCurPoints[i - 1];
                DPoint aCur = aDeflector->mCurPoints[i];

                if (aDeflector->mThickness <= 1.5f)
                {
                    g->DrawLine((int)aPrev.mX, (int)aPrev.mY, (int)aCur.mX, (int)aCur.mY);
                }
                else
                {
                    SexyVector2 aPerp = SexyVector2((float)(aCur.mX - aPrev.mX),
                        (float)(aCur.mY - aPrev.mY)).Normalize().Perp();
                    DPoint anOfs = TransformFPoint(mDrawTransform, DPoint(aPerp.x, aPerp.y));

                    DPoint aQuad[4];
                    aQuad[0] = aPrev + anOfs * aDeflector->mThickness;
                    aQuad[1] = aCur + anOfs * aDeflector->mThickness;
                    aQuad[2] = aCur - anOfs * aDeflector->mThickness;
                    aQuad[3] = aPrev - anOfs * aDeflector->mThickness;

                    for (int j = 0; j < 4; j++)
                        g->DrawLine((int)aQuad[j].mX, (int)aQuad[j].mY,
                            (int)aQuad[(j + 1) % 4].mX, (int)aQuad[(j + 1) % 4].mY);
                }
            }
        }
    }

    // Forces
    for (int aForceIdx = 0; aForceIdx < (int)aLayerDef->mForceVector.size(); aForceIdx++)
    {
        PIForce* aForce = &aLayerDef->mForceVector[aForceIdx];
        bool isActive = aForce->mActive.GetLastKeyframe(mFrameNum) > 0.99f;

        if ((aForce->mVisible && isActive) || mDebug)
        {
            g->SetColor(isActive ? Color(255, 0, 255) : Color(64, 0, 64));

            for (int i = 0; i < 4; i++)
                g->DrawLine((int)aForce->mCurPoints[i].mX, (int)aForce->mCurPoints[i].mY,
                    (int)aForce->mCurPoints[(i + 1) % 4].mX, (int)aForce->mCurPoints[(i + 1) % 4].mY);

            float anAngle = DegToRad(-aForce->mAngle.GetValueAt(mFrameNum, 0.0f));
            anAngle += DegToRad(-aForce->mDirection.GetValueAt(mFrameNum, 0.0f));

            Transform aTransform;
            aTransform.RotateRad(-anAngle);

            DPoint anArrow[3] =
                { DPoint(5, 0), DPoint(-5, -10), DPoint(-5, 10) };

            for (int i = 0; i < 3; i++)
            {
                DPoint aStart = TransformFPoint(aTransform.GetMatrix(), anArrow[i]) + aForce->mCurPoints[4];
                DPoint anEnd = TransformFPoint(aTransform.GetMatrix(), anArrow[(i + 1) % 3]) + aForce->mCurPoints[4];
                g->DrawLine((int)aStart.mX, (int)aStart.mY, (int)anEnd.mX, (int)anEnd.mY);
            }
        }
    }

    g->PopState();
}

static float WrapFloat(float theValue, int theRepeatCount)
{
    if (theRepeatCount == 1)
        return theValue;
    float aValue = theValue * theRepeatCount;
    return aValue - (int)aValue;
}

void PIEffect::DrawParticleGroup(Graphics* g, PILayer* theLayer, PIEmitterInstance* theEmitterInstance,
    PIParticleGroup* theParticleGroup, bool isDarkenPass)
{
    SexyAutoPerf anAutoPerf("PIEffect::DrawParticleGroup");

    if (!theEmitterInstance->mWasActive)
        return;

    Color aLayerColor(
        mColor.mRed * theLayer->mColor.mRed / 255,
        mColor.mGreen * theLayer->mColor.mGreen / 255,
        mColor.mBlue * theLayer->mColor.mBlue / 255,
        mColor.mAlpha * theLayer->mColor.mAlpha / 255);
    bool isTinted = aLayerColor != Color::White;

    PIParticleInstance* aParticle = theParticleGroup->mHead;
    while (aParticle != nullptr)
    {
        PIParticleDef* aParticleDef = aParticle->mParticleDef;
        float aLifePct = aParticle->mLifePct;
        PIParticleInstance* aNext = aParticle->mNext;

        // The darken pass only draws intense particles that preserve their color
        if ((!aParticleDef->mIntense || !aParticleDef->mPreserveColor) && isDarkenPass)
        {
            aParticle = aNext;
            continue;
        }

        PIEmitter* anEmitter = aParticle->mEmitterSrc;
        g->SetDrawMode((aParticleDef->mIntense && !isDarkenPass) ?
            Graphics::DRAWMODE_ADDITIVE : Graphics::DRAWMODE_NORMAL);

        PITexture* aTexture = mDef->mTextureVector[aParticleDef->mTextureIdx];

        DDImage* anImage;
        Rect aSrcRect;
        if (!aTexture->mImageVector.empty())
        {
            anImage = aTexture->mImageVector[aParticle->mImgIdx];
            aSrcRect = Rect(0, 0, anImage->mWidth, anImage->mHeight);
        }
        else
        {
            anImage = aTexture->mImageStrip;
            aSrcRect = anImage->GetCelRect(aParticle->mImgIdx);
        }

        // Base color
        ulong aColor;
        if (aParticleDef->mRandomGradientColor)
        {
            if (aParticleDef->mUseKeyColorsOnly)
            {
                PIInterpolator* anInterp = &aParticleDef->mColor;
                int aKeyIdx = (int)min(
                    anInterp->mInterpolatorPointVector.size() * aParticle->mGradientRand,
                    anInterp->mInterpolatorPointVector.size() - 1);
                aColor = anInterp->GetKeyframeNum(aKeyIdx);
            }
            else
            {
                aColor = aParticleDef->mColor.GetValueAt(aParticle->mGradientRand);
            }
        }
        else if (aParticleDef->mUseNextColorKey)
        {
            aColor = aParticleDef->mColor.GetKeyframeNum(
                (aParticle->mNum / aParticleDef->mNumberOfEachColor)
                % (int)aParticleDef->mColor.mInterpolatorPointVector.size());
        }
        else
        {
            aColor = aParticleDef->mColor.GetValueAt(
                WrapFloat(aLifePct, aParticleDef->mRepeatColor + 1));
        }

        if (aParticleDef->mGetColorFromLayer)
            aColor = (aColor & 0xFF000000) | (aParticle->mBkgColor & 0x00FFFFFF);
        if (aParticleDef->mGetTransparencyFromLayer)
            aColor = (aParticle->mBkgColor & 0xFF000000) | (aColor & 0x00FFFFFF);

        // Tint
        float aTintStrength =
            theEmitterInstance->mEmitterInstanceDef->mValues[10].GetValueAt(mFrameNum, 0.0f)
            * anEmitter->mValues[PIEmitter::VALUE_TINT_STRENGTH].GetValueAt(mFrameNum, 1.0f);
        aColor = InterpColor(aColor, theEmitterInstance->mTintColor.ToInt(), aTintStrength);

        // Alpha
        uint aKeyAlpha = aParticleDef->mAlpha.GetValueAt(WrapFloat(aLifePct, aParticleDef->mRepeatAlpha + 1));

        float aVisibility = theEmitterInstance->mEmitterInstanceDef->mValues[9].GetValueAt(mFrameNum, 0.0f);
        aVisibility = aParticleDef->mValues[22].GetValueAt(mFrameNum, 0.0f) * aVisibility;
        int anAlpha = (int)(anEmitter->mValues[PIEmitter::VALUE_VISIBILITY].GetValueAt(mFrameNum, 1.0f)
            * aVisibility * aKeyAlpha);

        if (isDarkenPass)
            aColor &= 0xFF000000;

        Color aDrawColor = Color::FromInt((aColor & 0x00FFFFFF) | (anAlpha << 24));

        if (isTinted)
        {
            aDrawColor = Color(
                aLayerColor.mRed * aDrawColor.mRed / 255,
                aLayerColor.mGreen * aDrawColor.mGreen / 255,
                aLayerColor.mBlue * aDrawColor.mBlue / 255,
                aLayerColor.mAlpha * aDrawColor.mAlpha / 255);
        }

        if (aDrawColor.mAlpha != 0)
        {
            g->SetColor(aDrawColor);

            Transform aTransform;
            aTransform.SetMatrix(SexyTransform2D(mDrawTransform * aParticle->mTransform.GetMatrix()));
            g->DrawImageTransform(anImage, aTransform, aSrcRect, 0.0f, 0.0f);

            mLastDrawnPixelCount = (int)(anImage->mWidth * anImage->mHeight
                * fabsf(aParticle->mTransformScaleFactor) + mLastDrawnPixelCount);
            aParticle->mHasDrawn = true;
        }

        aParticle = aNext;
    }
}

void* PIEffect::ReadBytes(void *theData, int theSize)
{
    for (int i = 0; i < theSize; i++)
    {
        if (mBufPos == 1024)
        {
            mBufPos = 0;

            int aNumWords = p_fread(mBuf, 1, 1024, mFP) / 4;

            for (int j = 0; j < aNumWords; j++)
                mFileChecksum += ((int*)mBuf)[j] ^ j;
        }

        ((uchar*)theData)[i] = mBuf[mBufPos++];
    }

    return theData;
}

std::string PIEffect::ReadString()
{
    int aLength = ReadByte();

    std::string aString;
    aString.resize(aLength);

    if (aLength > 0)
        ReadBytes((void*)aString.c_str(), aLength);

    return aString;
}

std::string PIEffect::ReadStringS()
{
    int aLength = ReadShort();

    if (aLength == -1)
    {
        ReadShort();
        aLength = ReadShort();
    }
    else if ((aLength & 0x8000) != 0)
    {
        std::string aString = mStringVector[aLength & 0x7FFF];
        mStringVector.push_back(aString);
        return aString;
    }

    std::string aString;
    aString.resize(aLength);

    if (aLength > 0)
        ReadBytes((void*)aString.c_str(), aLength);

    mStringVector.push_back(aString);
    mStringVector.push_back(aString);

    return aString;
}

void PIEffect::ReadValue2D(PIValue2D* theValue2D)
{
    int aCount = ReadShort();

    std::vector<float> aTimes;
    std::vector<DPoint > aPoints;
    std::vector<DPoint > aControlPoints;

    bool aHasCurve = false;

    if (mIsPPF && aCount > 1)
        aHasCurve = ReadByte() != 0;

    for (int i = 0; i < aCount; i++)
    {
        ExpectCmd("CKey");

        float aTime = ReadInt();
        aTimes.push_back(aTime);

        double aX = ReadFloat();
        double aY = ReadFloat();
        DPoint aPoint(aX, aY);
        aPoints.push_back(aPoint);

        if (!mIsPPF || aHasCurve)
        {
            double anInX = ReadFloat();
            double anInY = ReadFloat();

            if (i > 0)
                aControlPoints.push_back(DPoint(anInX + aPoint.mX, anInY + aPoint.mY));

            double anOutX = ReadFloat();
            double anOutY = ReadFloat();
            aControlPoints.push_back(DPoint(anOutX + aPoint.mX, anOutY + aPoint.mY));
        }

        if (!mIsPPF)
        {
            ReadInt();
            aHasCurve |= (ReadInt() & 1) == 0;
        }

        PIValuePoint2D aValuePoint;
        aValuePoint.mValue = aPoint;
        aValuePoint.mTime = aTime;
        theValue2D->mValuePoint2DVector.push_back(aValuePoint);
    }

    if (aCount > 1 && aHasCurve)
        theValue2D->mBezier.Init(&aPoints[0], &aControlPoints[0], &aTimes[0], aCount);
}

void PIEffect::ReadEPoint(PIValue2D* theValue2D)
{
    int aCount = ReadShort();

    for (int i = 0; i < aCount; i++)
    {
        ExpectCmd("CPointKey");

        PIValuePoint2D aValuePoint;
        aValuePoint.mTime = ReadInt();
        aValuePoint.mValue.mX = ReadFloat();
        aValuePoint.mValue.mY = ReadFloat();
        theValue2D->mValuePoint2DVector.push_back(aValuePoint);
    }
}

void PIEffect::ReadValue(PIValue* theValue)
{
    SexyAutoPerf anAutoPerf("PIEffect::ReadValue");

    std::vector<float> aTimes;
    std::vector<DPoint > aPoints;
    std::vector<DPoint > aControlPoints;

    uchar aFlags = 0;

    if (mIsPPF)
        aFlags = ReadByte();

    int aCount = aFlags & 7;

    if (!mIsPPF || aCount == 7)
        aCount = ReadShort();

    bool aHasCurve = false;

    if (aCount > 1)
        aHasCurve = (aFlags & 8) != 0;

    theValue->mValuePointVector.resize(aCount);

    for (int i = 0; i < aCount; i++)
    {
        std::string aCmd;

        if (!mIsPPF)
            aCmd = ReadStringS();

        if (mIsPPF || aCmd == "CDataKey" || aCmd == "CDataOverLifeKey")
        {
            float aTime;

            if ((aFlags & 0x10) != 0 && i == 0)
                aTime = 0.0f;
            else if (aCmd == "CDataKey")
                aTime = ReadInt();
            else
                aTime = ReadFloat();

            aTimes.push_back(aTime);

            float aValue;

            if (i == 0 && (aFlags & 0x60) != 0)
            {
                if ((aFlags & 0x60) == 0x20)
                    aValue = 0.0f;
                else if ((aFlags & 0x60) == 0x40)
                    aValue = 1.0f;
                else
                    aValue = 2.0f;
            }
            else
                aValue = ReadFloat();

            aPoints.push_back(DPoint(aTime, aValue));

            if (!mIsPPF || aHasCurve)
            {
                double anInX = ReadFloat();
                double anInY = ReadFloat();

                if (i > 0)
                    aControlPoints.push_back(DPoint(anInX + aTime, anInY + aValue));

                double anOutX = ReadFloat();
                double anOutY = ReadFloat();
                aControlPoints.push_back(DPoint(anOutX + aTime, anOutY + aValue));
            }

            if (!mIsPPF)
            {
                ReadInt();
                aHasCurve |= (ReadInt() & 1) == 0;
            }

            theValue->mValuePointVector[i].mValue = aValue;
            theValue->mValuePointVector[i].mTime = aTime;
        }
        else
            Fail("CDataKey or CDataOverLifeKey expected");
    }

    // Two equal values with no curve collapse to one
    if (!aHasCurve && theValue->mValuePointVector.size() == 2 &&
        theValue->mValuePointVector[1].mValue == theValue->mValuePointVector[0].mValue)
    {
        theValue->mValuePointVector.pop_back();
    }

    if (aCount > 1 && aHasCurve)
        theValue->mBezier.Init(&aPoints[0], &aControlPoints[0], &aTimes[0], aCount);
}

void PIEffect::ReadEmitterType(PIEmitter* theEmitter)
{
    ReadInt();
    theEmitter->mName = ReadString();
    theEmitter->mKeepInOrder = ReadBool();
    ReadInt();
    theEmitter->mOldestInFront = ReadBool();

    int aNumParticleDefs = ReadShort();

    for (int i = 0; i < aNumParticleDefs; i++)
    {
        PIParticleDef aDef;

        ExpectCmd("CEmParticleType");

        for (int j = 0; j < 16; j++)
            ReadInt();

        aDef.mIntense = ReadBool();
        aDef.mSingleParticle = ReadBool();
        aDef.mPreserveColor = ReadBool();
        aDef.mAttachToEmitter = ReadBool();
        aDef.mAttachVal = ReadFloat();
        aDef.mFlipHorz = ReadBool();
        aDef.mFlipVert = ReadBool();
        aDef.mAnimStartOnRandomFrame = ReadBool();
        aDef.mRepeatColor = ReadInt();
        aDef.mRepeatAlpha = ReadInt();
        aDef.mLinkTransparencyToColor = ReadBool();
        aDef.mName = ReadString();
        aDef.mAngleAlignToMotion = ReadBool();
        aDef.mAngleRandomAlign = ReadBool();
        aDef.mAngleKeepAlignedToMotion = ReadBool();
        aDef.mAngleValue = ReadInt();
        aDef.mAngleAlignOffset = ReadInt();
        aDef.mAnimSpeed = ReadInt();
        aDef.mRandomGradientColor = ReadBool();
        ReadInt();
        aDef.mTextureIdx = ReadInt();

        int aNumColors = ReadShort();

        for (int j = 0; j < aNumColors; j++)
        {
            ExpectCmd("CColorPoint");

            uchar aRed = ReadByte();
            uchar aGreen = ReadByte();
            uchar aBlue = ReadByte();

            PIInterpolatorPoint aPoint;
            aPoint.mValue = 0xFF000000 | (aRed << 16) | (aGreen << 8) | aBlue;
            aPoint.mTime = ReadFloat();
            aDef.mColor.mInterpolatorPointVector.push_back(aPoint);
        }

        int aNumAlphas = ReadShort();

        for (int j = 0; j < aNumAlphas; j++)
        {
            ExpectCmd("CAlphaPoint");

            uchar anAlpha = ReadByte();

            PIInterpolatorPoint aPoint;
            aPoint.mValue = anAlpha;
            aPoint.mTime = ReadFloat();
            aDef.mAlpha.mInterpolatorPointVector.push_back(aPoint);
        }

        for (int j = 0; j < 23; j++)
            ReadValue(&aDef.mValues[j]);

        aDef.mRefPointOfs.mX = ReadFloat();
        aDef.mRefPointOfs.mY = ReadFloat();

        if (!mIsPPF)
        {
            // Non-PPF files store the offset in pixels
            MemoryImage* anImage = mDef->mTextureVector[aDef.mTextureIdx]->mImageVector[0].operator->();
            aDef.mRefPointOfs.mX /= anImage->mWidth;
            aDef.mRefPointOfs.mY /= anImage->mHeight;
        }

        ReadInt();
        ReadInt();
        aDef.mLockAspect = ReadBool();
        ReadValue(&aDef.mValues[25]);
        ReadValue(&aDef.mValues[26]);
        ReadValue(&aDef.mValues[27]);
        aDef.mAngleRange = ReadInt();
        aDef.mAngleOffset = ReadInt();
        aDef.mGetColorFromLayer = ReadBool();
        aDef.mUpdateColorFromLayer = ReadBool();
        aDef.mUseEmitterAngleAndRange = ReadBool();
        ReadValue(&aDef.mValues[23]);
        ReadValue(&aDef.mValues[24]);
        ReadInt();

        PIValue anUnusedValue;
        ReadValue(&anUnusedValue);

        aDef.mUseKeyColorsOnly = ReadBool();
        aDef.mUpdateTransparencyFromLayer = ReadBool();
        aDef.mUseNextColorKey = ReadBool();
        aDef.mNumberOfEachColor = ReadInt();
        aDef.mGetTransparencyFromLayer = ReadBool();

        if (theEmitter->mOldestInFront)
            theEmitter->mParticleDefVector.insert(theEmitter->mParticleDefVector.begin(), aDef);
        else
            theEmitter->mParticleDefVector.push_back(aDef);
    }

    ReadInt();

    for (int i = 0; i < 42; i++)
        ReadValue(&theEmitter->mValues[i]);

    theEmitter->mIsSuperEmitter = theEmitter->mValues[0].mValuePointVector.size() != 0;

    ReadInt();
    ReadInt();
}

void PIEffect::WriteToCache()
{
    // TODO: Implement
}
