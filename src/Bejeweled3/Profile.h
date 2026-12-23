#pragma once

#include <Common.h>

#include "Bej3App.h"

namespace Sexy
{
    class Profile
    {
    public:
        enum
        {
            STAT_SECONDS_PLAYED,
            STAT_POINTS,
            STAT_GEMS_CLEARED,
            STAT_FLAMEGEMS_USED,
            STAT_LASERGEMS_USED,
            STAT_HYPERCUBES_USED,
            STAT_NUM_MOVES,
            STAT_BLAZING_SPEED_EXPLOSION,
            STAT_FLAMEGEMS_MADE,
            STAT_LASERGEMS_MADE,
            STAT_HYPERCUBES_MADE,
            STAT_NUM_GOOD_MOVES,
            STAT_SUPERNOVAS_MADE,
            STAT_SPEEDY,
            STAT_INFERNO_COUNT,
            STAT_BIGGESTMATCH,
            STAT_BIGGESTMOVE,
            STAT_MATCHES,
            STAT_CASCADES,
            STAT_COINS,
            STAT_BLITZ_BEST_SCORE,
            NUM_STATS,
        };

        enum
        {
            TUTORIAL_BASICS,
            TUTORIAL_FLAME,
            TUTORIAL_LASER,
            TUTORIAL_HYPERCUBE,
            TUTORIAL_MULTIPLIER,
            TUTORIAL_OTHER_MODE,
            TUTORIAL_SUPERNOVA,
            TUTORIAL_BOOSTS,
            TUTORIAL_COIN,
        };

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

        int mStats[NUM_STATS];

        // TODO: Use constants for these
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

    protected:
        void ClearProfile();

        bool LoadProfileHelper(const std::wstring& theProfileName);

    public:
        Profile();
        ~Profile();

        bool CreateProfile(const std::wstring& theProfileName, bool clearProfile);

        void ReadProfileList(std::wstring& theProfileList);
        void WriteProfileList();

        bool LoadProfile(const std::wstring& theProfileName);

        bool ListAddName(const std::wstring& theName);
        bool ListRemoveName(const std::wstring& theName);

        bool WriteProfile();

        bool DeleteProfile(const std::wstring& theProfileName);

        float GetRankAtPoints(int64 thePoints);

        bool GetAnyProfile();

        void MoveProfileFilesHelper(const std::string& theFrom, const std::string& theTo);
        void MoveProfileFiles();

        std::wstring GetProfile(int id);
        std::string GetProfileDir(const std::wstring& theProfileName);

        bool HasClearedTutorial(int tutorialId);
        void SetTutorialCleared(int tutorialId, bool cleared);
    };
}
