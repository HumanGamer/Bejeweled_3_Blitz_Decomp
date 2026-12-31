#pragma once

#include "Common.h"
#include "SexyMath.h"

#define CV_NUM_SPLINE_POINTS 8192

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
            RAMP_NONE,
            RAMP_LINEAR,
            RAMP_SLOW_TO_FAST,
            RAMP_FAST_TO_SLOW,
            RAMP_SLOW_FAST_SLOW,
            RAMP_FAST_SLOW_FAST,
            RAMP_CURVEDATA
        };

        enum
        {
            DFLAG_NOCLIP = 0x1,
            DFLAG_SINGLETRIGGER = 0x2,
            DFLAG_OUTPUTSYNC = 0x4,
            DFLAG_HERMITE = 0x8,
            DFLAG_AUTOINC = 0x10,
        };

        struct DataPoint
        {
            float mX;
            float mY;
            float mAngleDeg;
        };

        typedef std::vector<DataPoint> DataPointVector;

        class CurveCacheRecord
        {
        public:
            float mTable[CV_NUM_SPLINE_POINTS];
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

        double GetOutVal(double theInVal);
        double GetOutVal();

        double GetInVal();
        double GetInValAtUpdate(int theInt);
        bool SetInVal(double theVal);
        bool IncInVal(double theInc);
        bool IncInVal();

        void SetCurve(const std::string& theString, CurvedVal* linkedCurve = nullptr);
        void SetCurveMult(const std::string& theString, CurvedVal* linkedCurve = nullptr);

        void SetConstant(double num);

        bool IsInitialized();

        bool CheckInThreshold(double threshold);
        bool CheckUpdatesFromEndThreshold(int updatesFromEnd = 1);
        int GetLengthInUpdates();
        bool HasBeenTriggered();
        bool IsDoingCurve();

        operator double() { return GetOutVal(); }

        typedef std::map<std::string, CurveCacheRecord> CurveCacheMap;
        static CurveCacheMap mCurveCacheMap;
    };
}
