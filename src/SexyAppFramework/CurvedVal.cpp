#include "CurvedVal.h"

#include "SexyAppBase.h"

using namespace Sexy;

CurvedVal::CurveCacheMap CurvedVal::mCurveCacheMap;

//////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////

CurvedVal::CurveCacheRecord::CurveCacheRecord()
{
	// TODO: Implement
}

CurvedVal::CurveCacheRecord::CurveCacheRecord(const CurveCacheRecord &theOther)
{
	// TODO: Implement
}

CurvedVal::CurveCacheRecord::~CurveCacheRecord()
{
	// TODO: Implement
}

//////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////

CurvedVal::CurvedVal()
{
    InitVarDefaults();
}

void CurvedVal::InitVarDefaults()
{
    mMode = MODE_CLAMP;
    mRamp = RAMP_NONE;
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

bool CurvedVal::CheckCurveChange()
{
	if (mDataP == nullptr)
		return false;

	if (*mDataP == mCurDataPStr)
		return false;

	mCurDataPStr = *mDataP;
	ParseDataString(mCurDataPStr);
	return true;
}

void CurvedVal::GenerateTable(std::vector<DataPoint> *points, float *theFloatPtr, int theInt)
{
	// TODO: Implement
}

static int CharToInt(char theChar) // base-90 digit; '\\' is skipped
{
	if (theChar >= '\\')
		theChar--;
	return theChar - '#';
}

static float CharToFloat(char theChar)
{
	return CharToInt(theChar) / 90.0f;
}

static float StringToAngle(const std::string& theString) // 3 base-90 digits -> degrees
{
	int aVal = CharToInt(theString[0]);
	aVal = aVal * 90 + CharToInt(theString[1]);
	aVal = aVal * 90 + CharToInt(theString[2]);
	return (float) (aVal * 360.0 / (90 * 90 * 90));
}

void CurvedVal::ParseDataString(const std::string& theDataString)
{
	mIncRate = 0;
	mOutMin = 0;
	mOutMax = 1;
	mSingleTrigger = false;
	mNoClip = false;
	mOutputSync = false;
	mIsHermite = false;
	mAutoInc = false;

	int aVersion = 0;
	if ((theDataString[0] >= 'a') && (theDataString[0] <= 'b'))
		aVersion = theDataString[0] - 'a';

	int aCurPos = 1;

	if (aVersion >= 1)
	{
		int aFlags = CharToInt(theDataString[1]);
		mNoClip        = (aFlags & DFLAG_NOCLIP) != 0;
		mSingleTrigger = (aFlags & DFLAG_SINGLETRIGGER) != 0;
		mOutputSync    = (aFlags & DFLAG_OUTPUTSYNC) != 0;
		mIsHermite     = (aFlags & DFLAG_HERMITE) != 0;
		mAutoInc       = (aFlags & DFLAG_AUTOINC) != 0;
		aCurPos++;
	}

	int aCommaPos = theDataString.find(',', aCurPos);
	if (aCommaPos == -1)
	{
		mIsHermite = true;
		return;
	}

	double aVal = 0;
	StringToDouble(theDataString.substr(aCurPos, aCommaPos - aCurPos), &aVal);
	mOutMin = aVal;
	aCurPos = aCommaPos + 1;

	aCommaPos = theDataString.find(',', aCurPos);
	if (aCommaPos == -1)
		return;
	aVal = 0;
	StringToDouble(theDataString.substr(aCurPos, aCommaPos - aCurPos), &aVal);
	mOutMax = aVal;
	aCurPos = aCommaPos + 1;

	aCommaPos = theDataString.find(',', aCurPos);
	if (aCommaPos == -1)
		return;
	aVal = 0;
	StringToDouble(theDataString.substr(aCurPos, aCommaPos - aCurPos), &aVal);
	mIncRate = aVal;
	aCurPos = aCommaPos + 1;

	if (aVersion >= 1)
	{
		aCommaPos = theDataString.find(',', aCurPos);
		if (aCommaPos == -1)
			return;
		aVal = 0;
		StringToDouble(theDataString.substr(aCurPos, aCommaPos - aCurPos), &aVal);
		mInMax = aVal;
		aCurPos = aCommaPos + 1;
	}

	std::string aCurveString = theDataString.substr(aCurPos);

	CurveCacheMap::iterator anItr = mCurveCacheMap.find(aCurveString);
	if (anItr != mCurveCacheMap.end())
	{
		mCurveCacheRecord = &anItr->second;
		return;
	}

	anItr = mCurveCacheMap.insert(CurveCacheMap::value_type(aCurveString, CurveCacheRecord())).first;
	mCurveCacheRecord = &anItr->second;

	DataPointVector aDataPointVector;
	float aCurTime = 0;

	while (aCurPos < (int) theDataString.length())
	{
		char aChar = theDataString[aCurPos++];

		DataPoint aDataPoint;
		aDataPoint.mX = aCurTime;
		aDataPoint.mY = CharToFloat(aChar);

		if (mIsHermite)
		{
			std::string anAngleStr = theDataString.substr(aCurPos, 3);
			aDataPoint.mAngleDeg = StringToAngle(anAngleStr);
			aCurPos += 3;
		}
		else
			aDataPoint.mAngleDeg = 0;

		aDataPointVector.push_back(aDataPoint);

		// Spaces advance time by 0.1; the next non-space char is a fractional step
		while (aCurPos < (int) theDataString.length())
		{
			char aChar = theDataString[aCurPos++];
			if (aChar != ' ')
			{
				aCurTime = min(aCurTime + CharToFloat(aChar) * 0.1f, 1.0f);
				break;
			}
			aCurTime += 0.1f;
		}
	}

	GenerateTable(&aDataPointVector, mCurveCacheRecord->mTable, CV_NUM_SPLINE_POINTS);
	mCurveCacheRecord->mDataStr = theDataString;

	mCurveCacheRecord->mHermiteCurve.mPoints.clear();
	for (int i = 0; i < (int) aDataPointVector.size(); i++)
	{
		float anAngleRad = aDataPointVector[i].mAngleDeg * SEXY_PI / 180.0f;

		SexyMathHermite::SPoint aPoint;
		aPoint.mX = aDataPointVector[i].mX;
		aPoint.mFx = aDataPointVector[i].mY;
		aPoint.mFxPrime = tanf(anAngleRad);
		mCurveCacheRecord->mHermiteCurve.mPoints.push_back(aPoint);
	}
	mCurveCacheRecord->mHermiteCurve.Rebuild();
}

double CurvedVal::GetOutVal(double theInVal)
{
	switch (mRamp)
	{
		case RAMP_NONE:
		case RAMP_LINEAR:
			if (mMode == MODE_PING_PONG)
			{
				double aPos = (theInVal - mInMin) / (mInMax - mInMin);
				if (theInVal - mInMin > (mInMax - mInMin) / 2)
					aPos = 1.0 - aPos;
				return mOutMin + aPos * (mOutMax - mOutMin) * 2;
			}
			if (mInMin == mInMax)
				return mOutMin;
			return mOutMin + (theInVal - mInMin) / (mInMax - mInMin) * (mOutMax - mOutMin);

		case RAMP_SLOW_TO_FAST:
		{
			double aPos = (theInVal - mInMin) / (mInMax - mInMin) * SEXY_PI_SHORT / 2;
			if (mMode == MODE_PING_PONG)
				aPos *= 2;
			if (aPos > SEXY_PI_SHORT / 2)
				aPos = SEXY_PI_SHORT - aPos;
			return mOutMin + (1.0 - cos(aPos)) * (mOutMax - mOutMin);
		}

		case RAMP_FAST_TO_SLOW:
		{
			double aPos = (theInVal - mInMin) / (mInMax - mInMin) * SEXY_PI_SHORT / 2;
			if (mMode == MODE_PING_PONG)
				aPos *= 2;
			return mOutMin + sin(aPos) * (mOutMax - mOutMin);
		}

		case RAMP_SLOW_FAST_SLOW:
		{
			double aPos = (theInVal - mInMin) / (mInMax - mInMin) * SEXY_PI_SHORT;
			if (mMode == MODE_PING_PONG)
				aPos *= 2;
			return mOutMin + (1.0 - cos(aPos)) / 2 * (mOutMax - mOutMin);
		}

		case RAMP_FAST_SLOW_FAST:
		{
			double aPos = (theInVal - mInMin) / (mInMax - mInMin) * SEXY_PI_SHORT;
			if (mMode == MODE_PING_PONG)
				aPos *= 2;
			if (aPos > SEXY_PI_SHORT)
				aPos = SEXY_PI_SHORT * 2 - aPos;

			double aVal;
			if (aPos < SEXY_PI_SHORT / 2)
				aVal = sin(aPos);
			else
				aVal = 2.0 - sin(aPos);
			return mOutMin + aVal / 2 * (mOutMax - mOutMin);
		}

		case RAMP_CURVEDATA:
		{
			CheckCurveChange();

			if (mCurveCacheRecord == nullptr)
				return 0;
			if (mInMax - mInMin == 0)
				return 0;

			float aCheckInVal = min((float)((theInVal - mInMin) / (mInMax - mInMin)), 1.0f);

			if (mMode == MODE_PING_PONG)
			{
				if (aCheckInVal > 0.5f)
					aCheckInVal = (1.0f - aCheckInVal) * 2;
				else
					aCheckInVal *= 2;
			}

			if (mIsHermite)
			{
				double anOutVal = mOutMin + mCurveCacheRecord->mHermiteCurve.Evaluate(aCheckInVal) * (mOutMax - mOutMin);

				if (!mNoClip)
				{
					if (mOutMax > mOutMin)
						anOutVal = min(max(anOutVal, mOutMin), mOutMax);
					else
						anOutVal = max(min(anOutVal, mOutMin), mOutMax);
				}
				return anOutVal;
			}

			float aFloatIdx = aCheckInVal * (CV_NUM_SPLINE_POINTS - 1);
			int   anIdx     = (int)aFloatIdx;

			if (anIdx == CV_NUM_SPLINE_POINTS - 1)
				return mOutMin + mCurveCacheRecord->mTable[anIdx] * (mOutMax - mOutMin);

			float aFrac = aFloatIdx - anIdx;
			return mOutMin + (mCurveCacheRecord->mTable[anIdx] * (1.0f - aFrac) +
							  mCurveCacheRecord->mTable[anIdx + 1] * aFrac) * (mOutMax - mOutMin);
		}
	}

	return mOutMin;
}

double CurvedVal::GetOutVal()
{
	mCurOutVal = GetOutVal(GetInVal());
	return mCurOutVal;
}

double CurvedVal::GetInVal()
{
	double result = mInVal;
	if (mLinkedVal != nullptr)
	{
		if (mLinkedVal->mOutputSync)
			result = mLinkedVal->GetOutVal();
		else
			result = mLinkedVal->GetInVal();
	}
	else if (mAutoInc)
	{
		if (mAppUpdateCountSrc != nullptr)
			result = (double)(*mAppUpdateCountSrc - mInitAppUpdateCount) * mIncRate + mInMin;

		if (mMode == MODE_REPEAT || mMode == MODE_PING_PONG)
			result = fmod(result - mInMin, mInMax - mInMin) + mInMin;
		else if (result >= mInMax)
			result = mInMax;
	}
	if (mMode == MODE_PING_PONG)
	{
		double num = (result - mInMin) / (mInMax - mInMin);
		if (num > 0.5)
			num = 1.0 - num;
		return (mInMax - mInMin) * (num + num) + mInMin;
	}
	return result;
}

void CurvedVal::SetCurve(const std::string &theString, CurvedVal *linkedCurve)
{
    mDataP = nullptr;
    mCurDataPStr = nullptr;

    if (mAppUpdateCountSrc != nullptr)
        mInitAppUpdateCount = *mAppUpdateCountSrc;

    mTriggered = false;
    mLinkedVal = linkedCurve;
    mRamp = RAMP_CURVEDATA;

    ParseDataString(theString);

    mInVal = mInMin;
}

void CurvedVal::SetCurveMult(const std::string &theString, CurvedVal *linkedCurve)
{
	double outVal = GetOutVal();
	SetCurve(theString, linkedCurve);
	mOutMax *= outVal;
}

void CurvedVal::SetConstant(double num)
{
    mInVal = 0.0;
    mTriggered = false;
    mInMax = 0.0;
    mLinkedVal = nullptr;
    mInMin = 0.0;
    mRamp = RAMP_LINEAR;
    mOutMax = num;
    mOutMin = num;
}

bool CurvedVal::IsInitialized()
{
	return mRamp != RAMP_NONE;
}

bool CurvedVal::HasBeenTriggered()
{
	if (mAutoInc)
	{
		if (GetInVal() == mInMax)
		{
			mTriggered = true;
			return true;
		}

		mTriggered = false;
	}

	return mTriggered;
}

bool CurvedVal::IsDoingCurve()
{
	return GetInVal() != mInMax && IsInitialized();
}
