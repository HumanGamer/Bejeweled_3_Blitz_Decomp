#pragma once

#include <Common.h>

#include "Bej3App.h"

namespace Sexy
{
    class Profile
    {
    public:
        std::vector<std::wstring> mProfileList;
        int64 mLastServerGMTTime;
        int64 mLastServerTimeDelta;
        int64 mLastTickOriginTime;
        int64 mLastTickOriginCalcTime;
        uint mGamesPlayedToday;
        std::wstring mLastFacebookId;
        std::wstring mProfileName;
        bool mNeedMoveProfileFiles;
        std::wstring mFacebookName;
        std::wstring mFacebookPassword;
        bool mFacebookAutoLogin;
        bool mIsNew;

        // TODO: Use constants for these
        int mStats[21];
        bool mQuestsCompleted[8][8];
        int mGameStats[5];
        int mBadgeLevels[12];

        int mOfflineRank;
        int64 mOfflineRankPoints;
        int mOnlineRank;
        int64 mOnlineRankPoints;
        int mOfflineGames;
        int mOnlineGames;
        bool mCustomCursors;
        uint mTutorialFlags;
        int mTipIdx;
        int mOfflineBoostCounts[NUM_BOOSTS];
        WStringWStringMap mLocalDataMap;

    public:
        // TODO: Implement

        bool CreateProfile(const std::wstring& theProfileName, bool clearProfile);

        void ReadProfileList(std::wstring& theProfileList);

        bool LoadProfile(const std::wstring& theProfileName);

        std::wstring GetProfile(int id);
    };
}
