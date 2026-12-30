#include "PIEffect.h"

#include "AutoCrit.h"
#include "DDImage.h"
#include "PakInterface.h"
#include "PerfTimer.h"

using namespace Sexy;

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

    TPoint<double> aPoint = mBezier.Evaluate(aCurveT);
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

PIParticleGroup::PIParticleGroup()
{
    mIsSuperEmitter = false;
    mWasEmitted = false;
    mHead = nullptr;
    mTail = nullptr;
    mCount = 0;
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
    // TODO: Implement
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

std::string PIEffect::GetNotesParam(const std::string &theNote, const std::string &theParam)
{
    // TODO: Implement
    return "";
}

bool PIEffect::IsActive()
{
    // TODO: Implement
    return false;
}

void PIEffect::Update()
{
    // TODO: Implement
}

void PIEffect::Draw(Graphics *g)
{
    // TODO: Implement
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
    std::vector<TPoint<double> > aPoints;
    std::vector<TPoint<double> > aControlPoints;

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
        TPoint<double> aPoint(aX, aY);
        aPoints.push_back(aPoint);

        if (!mIsPPF || aHasCurve)
        {
            double anInX = ReadFloat();
            double anInY = ReadFloat();

            if (i > 0)
                aControlPoints.push_back(TPoint<double>(anInX + aPoint.mX, anInY + aPoint.mY));

            double anOutX = ReadFloat();
            double anOutY = ReadFloat();
            aControlPoints.push_back(TPoint<double>(anOutX + aPoint.mX, anOutY + aPoint.mY));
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
    std::vector<TPoint<double> > aPoints;
    std::vector<TPoint<double> > aControlPoints;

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

            aPoints.push_back(TPoint<double>(aTime, aValue));

            if (!mIsPPF || aHasCurve)
            {
                double anInX = ReadFloat();
                double anInY = ReadFloat();

                if (i > 0)
                    aControlPoints.push_back(TPoint<double>(anInX + aTime, anInY + aValue));

                double anOutX = ReadFloat();
                double anOutY = ReadFloat();
                aControlPoints.push_back(TPoint<double>(anOutX + aTime, anOutY + aValue));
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
