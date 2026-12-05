#pragma once

#include "Common.h"
#include "SexyMath.h"

namespace Sexy
{
    class CurvedVal
    {
    public:
        enum
        {
            MODE_CLAMP,
            MODE_REPEAT,
            MODE_PING_PONG,
        };

        enum
        {
            RAMP_LINEAR,
            RAMP_SLOW_TO_FAST,
            RAMP_FAST_TO_SLOW,
            RAMP_SLOW_FAST_SLOW,
            RAMP_FAST_SLOW_FAST
        };

        struct DataPoint
        {
            float mX;
            float mY;
            float mAngleDeg;
        };

        class CurveCacheRecord
        {
        public:
            float mTable[8192];
            SexyMathHermite mHermiteCurve;
            std::string mDataStr;

        public:
            CurveCacheRecord();
            CurveCacheRecord(const CurveCacheRecord& theOther);
            ~CurveCacheRecord();
        };

    public:
        int mMode;
        int mRamp;

        double mIncRate;
        double mOutMin;
        double mOutMax;

        const char** mDataP;
        const char* mCurDataPStr;

        int mInitAppUpdateCount;
        int* mAppUpdateCountSrc;

        CurvedVal* mLinkedVal;
        CurveCacheRecord* mCurveCacheRecord;

        double mCurOutVal;
        double mPrevOutVal;

        double mInMin;
        double mInMax;

        bool mNoClip;
        bool mSingleTrigger;
        bool mOutputSync;
        bool mTriggered;
        bool mIsHermite;
        bool mAutoInc;

        double mPrevInVal;
        double mInVal;

    protected:
        void InitVarDefaults();
        bool CheckClamping();
        bool CheckCurveChange();
        void GenerateTable(std::vector<DataPoint>* points, float* theFloatPtr, int theInt);
        void ParseDataString(const std::string& theString);

    public:
        CurvedVal();

        void SetMode(int theMode);
        void SetRamp(int theRamp);

        void SetOutRange(double theMin, double theMax);
        void SetInRange(double theMin, double theMax);

        double GetOutVal(double theDouble);
        double GetOutVal();

        double GetInVal();
        double GetInValAtUpdate(int theInt);
        bool SetInVal(double theVal);
        bool IncInVal(double theInc);
        bool IncInVal();

        void SetCurve(const std::string& theString, CurvedVal* theCurve);
        void SetCurveMult(const std::string& theString, CurvedVal* theCurve);

        void SetConstant(double theDouble);

        bool IsInitialized();

        bool CheckInThreshold(double theDouble);
        bool CheckUpdatesFromEndThreshold(int theInt);
        int GetLengthInUpdates();
        bool HasBeenTriggered();
        bool IsDoingCurve();
    };
}
