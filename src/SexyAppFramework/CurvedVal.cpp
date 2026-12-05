#include "CurvedVal.h"

#include "SexyAppBase.h"

using namespace Sexy;

CurvedVal::CurvedVal()
{
    InitVarDefaults();
}

void CurvedVal::InitVarDefaults()
{
    mMode = MODE_CLAMP;
    mRamp = RAMP_LINEAR;
    mCurveCacheRecord = nullptr;
    mSingleTrigger = false;
    mNoClip = false;
    mOutputSync = false;
    mTriggered = false;
    mIsHermite = false;
    mAutoInc = false;
    mInitAppUpdateCount = 0;

    if (gSexyAppBase == nullptr)
        mAppUpdateCountSrc = nullptr;
    else
        mAppUpdateCountSrc = &gSexyAppBase->mUpdateCount;

    mOutMin = 0.0;
    mOutMax = 1.0;
    mLinkedVal = nullptr;
    mInMax = 1.0;
    mDataP = nullptr;
    mCurDataPStr = nullptr;
    mInMin = 0.0;
    mCurOutVal = 0.0;
    mInVal = 0.0;
    mPrevInVal = 0.0;
    mIncRate = 0.0;
    mPrevOutVal = 0.0;
}
