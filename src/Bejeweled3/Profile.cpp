#include "Profile.h"

#include "Dialog.h"
#include "FacebookWidget.h"
#include "WebBrowserWidget.h"

using namespace Sexy;

constexpr int profile_magic = 0x391BEEF5;
constexpr int profile_list_version = 7;
constexpr int profile_version = 62;

Profile::Profile()
{
    ClearProfile();
    mLastServerGMTTime = 0;
    mLastServerTimeDelta = 0;
    mGamesPlayedToday = 0;
    mLastTickOriginTime = 0;
    mLastTickOriginCalcTime = 0;
}

Profile::~Profile()
{
    if (mNeedMoveProfileFiles)
        MoveProfileFiles();

    WriteProfile();
    WriteProfileList();
}

void Profile::ClearProfile()
{
    mProfileName = _S("");
    mFacebookName = _S("");
    mFacebookPassword = _S("");
    mFacebookAutoLogin = false;
    mIsNew = true;

    mOfflineRank = 0;
    mOfflineRankPoints = 0;
    mOnlineRank = 0;
    mOnlineRankPoints = 0;
    mOfflineGames = 0;
    mOnlineGames = 0;

    for (int i = 0; i < 21; i++)
        mStats[i] = 0;

    for (int i = 0; i < 5; i++)
        mGameStats[i] = 0;

    for (int i = 0; i < 12; i++)
        mBadgeLevels[i] = 0;

    for (int i = 0; i < NUM_BOOSTS; i++)
        mOfflineBoostCounts[i] = 0;

    mCustomCursors = gApp->mCustomCursorsEnabled;
    mTutorialFlags = 0;
    mTipIdx = 0;
    mNeedMoveProfileFiles = false;

    memset(mQuestsCompleted, 0, sizeof(mQuestsCompleted));

    mLocalDataMap.clear();
}

bool Profile::LoadProfileHelper(const std::wstring& theProfileName)
{
    std::string aFileName = GetProfileDir(theProfileName) + "\\profile.dat";

    Buffer aBuffer;
    if (!gSexyApp->ReadBufferFromFile(aFileName, &aBuffer, false))
        return false;

    if (aBuffer.ReadLong() != profile_magic)
        return false;

    int aVersion = aBuffer.ReadLong();
    if (aVersion < 60)
        return false;

    mProfileName = theProfileName;
    mIsNew = false;

    mOfflineRank = aBuffer.ReadLong();

    for (int i = 0; i < 21; i++)
        mStats[i] = aBuffer.ReadLong();

    for (int i = 0; i < 5; i++)
        mGameStats[i] = aBuffer.ReadLong();

    for (int i = 0; i < 12; i++)
        mBadgeLevels[i] = aBuffer.ReadLong();

    mCustomCursors = aBuffer.ReadBoolean();
    mTutorialFlags = aBuffer.ReadLong();
    mTipIdx = aBuffer.ReadShort();

    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            mQuestsCompleted[i][j] = aBuffer.ReadBoolean();

    mFacebookName = aBuffer.ReadUTF8String();
    mFacebookPassword = aBuffer.ReadUTF8String();
    mFacebookAutoLogin = aBuffer.ReadBoolean();

    mLocalDataMap.clear();
    int aCount = aBuffer.ReadLong();
    for (int i = 0; i < aCount; i++)
    {
        SexyString aKey = aBuffer.ReadUTF8String();
        SexyString aValue = aBuffer.ReadUTF8String();
        mLocalDataMap[aKey] = aValue;
    }

    for (int i = 0; i < NUM_BOOSTS; i++)
        mOfflineBoostCounts[i] = aBuffer.ReadByte();

    mOnlineRank = aBuffer.ReadLong();
    mOnlineRankPoints = (uint) aBuffer.ReadLong();
    if (aVersion <= 60)
        mOnlineRankPoints = mStats[STAT_POINTS];
    else
        mOfflineRankPoints = (uint) aBuffer.ReadLong();

    mOfflineGames = aBuffer.ReadLong();
    mOnlineGames = aBuffer.ReadLong();

    if (aVersion >= 61)
    {
        mOfflineRankPoints |= (int64) aBuffer.ReadLong() << 32;
        mOnlineRankPoints |= (int64) aBuffer.ReadLong() << 32;
    }

    mOnlineRank = GetRankAtPoints(mOnlineRankPoints);
    mOfflineRank = GetRankAtPoints(mOfflineRankPoints);

    ListAddName(theProfileName);
    return true;
}

bool Profile::CreateProfile(const std::wstring &theProfileName, bool clearProfile)
{
    if ((!theProfileName.empty()) && (!ListAddName(theProfileName)))
    {
        // Name already exists: find the stored spelling (case-insensitive) for the message
        SexyString aName = theProfileName;
        for (int i = 0; i < (int) mProfileList.size(); i++)
        {
            if (_wcsicmp(mProfileList[i].c_str(), aName.c_str()) == 0)
            {
                aName = mProfileList[i];
                break;
            }
        }

        gApp->DoDialog(DIALOG_INFO, true, _S("SAME NAME"), _S("There is already a user named ") + aName, _S("OK"), Dialog::BUTTONS_FOOTER);
        return false;
    }

    Deltree(GetProfileDir(theProfileName));

    if (mNeedMoveProfileFiles)
        MoveProfileFiles();

    WriteProfile();

    if (clearProfile)
        ClearProfile();

    mProfileName = theProfileName;
    MkDir(GetProfileDir(theProfileName));

    return true;
}

void Profile::ReadProfileList(SexyString& theLastPlayer)
{
	mProfileList.clear();

	bool profilesDeleted = false;
    Buffer aUserBuffer;
	std::string aPath = GetAppDataFolder() + "users\\users.dat";

	if (gSexyApp->ReadBufferFromFile(aPath, &aUserBuffer, true))
	{
		int aMagic = aUserBuffer.ReadLong();
		int aVersion = aUserBuffer.ReadShort();

		if ((aMagic != profile_magic) || (aVersion < 5) || (aVersion > 7))
		{
			WriteProfileList();
			return;
		}

		theLastPlayer = aUserBuffer.ReadUTF8String();

		if (aVersion >= 6)
		{
			mLastFacebookId = aUserBuffer.ReadUTF8String();
			aUserBuffer.ReadBytes((uchar*) &mLastServerGMTTime, 8);
			aUserBuffer.ReadBytes((uchar*) &mLastServerTimeDelta, 8);
			mGamesPlayedToday = aUserBuffer.ReadLong();
		}

		if (aVersion >= 7)
		{
			aUserBuffer.ReadBytes((uchar*) &mLastTickOriginTime, 8);
			aUserBuffer.ReadBytes((uchar*) &mLastTickOriginCalcTime, 8);
		}

		for (;;)
		{
			SexyString aProfileNameString = aUserBuffer.ReadUTF8String();
			if (aProfileNameString.empty())
				break;

			if (LoadProfileHelper(aProfileNameString))
				ListAddName(aProfileNameString);
			else
			{
				profilesDeleted = true;
				DeleteProfile(aProfileNameString);
			}
		}
	}

	// Server-time values are mirrored in the registry so they survive users.dat being deleted/rolled back
	std::string aPrevRegKey = gApp->mRegKey;
	gApp->mRegKey = "PopCap";

	int anInt = 0;
	if (gApp->RegistryReadInteger("BejBlitz_LSGMTT", &anInt))
		mLastServerGMTTime = max(mLastServerGMTTime, anInt);

	if (gApp->RegistryReadInteger("BejBlitz_LSTD", &anInt) && (mLastServerTimeDelta == 0))
		mLastServerTimeDelta = anInt;

	if (gApp->RegistryReadInteger("BejBlitz_GPT", &anInt))
		mGamesPlayedToday = max(mGamesPlayedToday, (uint) anInt);

	if (gApp->RegistryReadInteger("BejBlitz_LTOT", &anInt))
		mLastTickOriginTime = max(mLastTickOriginTime, anInt);

	if (gApp->RegistryReadInteger("BejBlitz_LTOCT", &anInt))
		mLastTickOriginCalcTime = max(mLastTickOriginCalcTime, anInt);

	gApp->mRegKey = aPrevRegKey;

	if (profilesDeleted)
		WriteProfileList();
}

void Profile::WriteProfileList()
{
    Buffer aBuffer;

    aBuffer.WriteLong(profile_magic);
    aBuffer.WriteShort(profile_list_version);
    aBuffer.WriteUTF8String(mProfileName);
    gApp->RegistryWriteString("LastUser", mProfileName);

    aBuffer.WriteUTF8String(mLastFacebookId);
    aBuffer.WriteBytes((const uchar*) &mLastServerGMTTime, 8);
    aBuffer.WriteBytes((const uchar*) &mLastServerTimeDelta, 8);
    aBuffer.WriteLong(mGamesPlayedToday);
    aBuffer.WriteBytes((const uchar*) &mLastTickOriginTime, 8);
    aBuffer.WriteBytes((const uchar*) &mLastTickOriginCalcTime, 8);

    // Mirror server-time values in the registry
    std::string aPrevRegKey = gApp->mRegKey;
    gApp->mRegKey = "PopCap";
    gApp->RegistryWriteInteger("BejBlitz_LSGMTT", (int) mLastServerGMTTime);
    gApp->RegistryWriteInteger("BejBlitz_LSTD", (int) mLastServerTimeDelta);
    gApp->RegistryWriteInteger("BejBlitz_GPT", mGamesPlayedToday);
    gApp->RegistryWriteInteger("BejBlitz_LTOT", (int) mLastTickOriginTime);
    gApp->RegistryWriteInteger("BejBlitz_LTOCT", (int) mLastTickOriginCalcTime);
    gApp->mRegKey = aPrevRegKey;

    for (int i = 0; i < (int) mProfileList.size(); i++)
        aBuffer.WriteUTF8String(mProfileList[i]);

    gApp->WriteBufferToFile(GetAppDataFolder() + "users\\users.dat", &aBuffer);
}

bool Profile::LoadProfile(const std::wstring &theProfileName)
{
    if (mNeedMoveProfileFiles)
        MoveProfileFiles();

    WriteProfile();

    if (LoadProfileHelper(theProfileName))
        return true;

    ListRemoveName(theProfileName);

    return false;
}

bool Profile::ListAddName(const std::wstring& theName)
{
    for (int i = 0; i < (int) mProfileList.size(); i++)
    {
        if (_wcsicmp(mProfileList[i].c_str(), theName.c_str()) == 0)
            return false;
    }

    mProfileList.push_back(theName);
    return true;
}

bool Profile::ListRemoveName(const std::wstring &theName)
{
    bool found = false;

    for (int i = 0; i < (int) mProfileList.size(); i++)
    {
        if (_wcsicmp(mProfileList[i].c_str(), theName.c_str()) == 0)
        {
            mProfileList.erase(mProfileList.begin() + i);
            found = true;
        }
    }

    return found;
}

bool Profile::WriteProfile()
{
    if (mProfileName.empty())
        return false;

    std::string aFileName = GetProfileDir(mProfileName) + "\\profile.dat";
    MkDir(GetFileDir(aFileName, false));

    Buffer aBuffer;
    aBuffer.WriteLong(profile_magic);
    aBuffer.WriteLong(profile_version);

    aBuffer.WriteLong(mOfflineRank);

    for (int i = 0; i < NUM_STATS; i++)
        aBuffer.WriteLong(mStats[i]);

    for (int i = 0; i < 5; i++)
        aBuffer.WriteLong(mGameStats[i]);

    for (int i = 0; i < 12; i++)
        aBuffer.WriteLong(mBadgeLevels[i]);

    aBuffer.WriteBoolean(mCustomCursors);
    aBuffer.WriteLong(mTutorialFlags);
    aBuffer.WriteShort(mTipIdx);

    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            aBuffer.WriteBoolean(mQuestsCompleted[i][j]);

    aBuffer.WriteUTF8String(mFacebookName);
    aBuffer.WriteUTF8String(mFacebookPassword);
    aBuffer.WriteBoolean(mFacebookAutoLogin);

    aBuffer.WriteLong(mLocalDataMap.size());
    for (std::map<SexyString, SexyString>::iterator anItr = mLocalDataMap.begin(); anItr != mLocalDataMap.end(); ++anItr)
    {
        aBuffer.WriteUTF8String(anItr->first);
        aBuffer.WriteUTF8String(anItr->second);
    }

    for (int i = 0; i < NUM_BOOSTS; i++)
        aBuffer.WriteByte((uchar) mOfflineBoostCounts[i]);

    aBuffer.WriteLong(mOnlineRank);
    aBuffer.WriteLong((int) mOnlineRankPoints);
    aBuffer.WriteLong((int) mOfflineRankPoints);
    aBuffer.WriteLong(mOfflineGames);
    aBuffer.WriteLong(mOnlineGames);
    aBuffer.WriteLong((int) (mOfflineRankPoints >> 32));
    aBuffer.WriteLong((int) (mOnlineRankPoints >> 32));

    gSexyApp->WriteBufferToFile(aFileName, &aBuffer);
    return true;
}

bool Profile::DeleteProfile(const SexyString& theProfileName)
{
    if (_wcsicmp(theProfileName.c_str(), mProfileName.c_str()) == 0)
    {
        // Deleting the active profile: reset the embedded browser's per-user storage
        gApp->mFacebookWidget->DestroyBrowsers();
        WebBrowserWidget::SetCookieStoreFileName(_S(""));
        WebBrowserWidget::SetCacheDir(_S(""));
        gApp->mFacebookWidget->CreateBrowsers();

        mProfileName = _S("");
    }

    if (!gSexyApp->mPlayingDemoBuffer)
    {
        Deltree(GetProfileDir(theProfileName));
        ListRemoveName(theProfileName);
    }

    return false;
}

float Profile::GetRankAtPoints(int64 thePoints)
{
    int64 aNewRank = 0;
    int64 aRankCutoff = 0;
    int64 aPointsLeft = thePoints;

    for (;;)
    {
        int64 aRankPoints = 250000;
        if (aNewRank > 0)
            aRankPoints = 250000 * (aNewRank + 1);

        aRankCutoff += aRankPoints;
        if (thePoints < aRankCutoff)
            break;

        aPointsLeft -= aRankPoints;
        aNewRank++;
    }

    return (float) aNewRank;
}

bool Profile::GetAnyProfile()
{
    for (int i = 0; i < (int) mProfileList.size(); i++)
    {
        const SexyString& aName = mProfileList[i];

        if (mNeedMoveProfileFiles)
            MoveProfileFiles();
        WriteProfile();

        if (LoadProfileHelper(aName))
            return true;

        ListRemoveName(aName);
    }

    return false;
}

void Profile::MoveProfileFilesHelper(const std::string& theFrom, const std::string& theTo)
{
    if (MoveFileExA(theFrom.c_str(), theTo.c_str(), MOVEFILE_COPY_ALLOWED | MOVEFILE_WRITE_THROUGH))
        return;

    // Move failed (e.g. across volumes or target exists) - fall back to copying
    WIN32_FIND_DATAA aFindData;
    HANDLE aHandle = FindFirstFileA((theFrom + "\\*.*").c_str(), &aFindData);
    if (aHandle == INVALID_HANDLE_VALUE)
        return;

    if (aFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
    {
        FindClose(aHandle);

        std::list<std::string> aDirList;
        aDirList.push_back("");

        while (aDirList.size() > 0)
        {
            std::string aDir = aDirList.front();
            aDirList.pop_front();

            aHandle = FindFirstFileA((theFrom + "\\" + aDir + "\\*.*").c_str(), &aFindData);
            if (aHandle != INVALID_HANDLE_VALUE)
            {
                MkDir(theTo + "\\" + aDir);

                do
                {
                    std::string aFile = aFindData.cFileName;
                    if ((aFile != "..") && (aFile != "."))
                    {
                        if (aFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                        {
                            if (aDir.length() > 0)
                                aDirList.push_back(aDir + "\\" + aFile);
                            else
                                aDirList.push_back(aFile);
                        }
                        else
                        {
                            CopyFileA((theFrom + "\\" + aDir + "\\" + aFile).c_str(),
                                      (theTo + "\\" + aDir + "\\" + aFile).c_str(), TRUE);
                        }
                    }
                }
                while (FindNextFileA(aHandle, &aFindData));

                FindClose(aHandle);
            }
        }
    }
    else
    {
        FindClose(aHandle);
        CopyFileA(theFrom.c_str(), theTo.c_str(), TRUE);
    }
}

void Profile::MoveProfileFiles()
{
    MoveProfileFilesHelper(GetProfileDir(_S("")), GetProfileDir(mProfileName));
    mNeedMoveProfileFiles = false;
}

std::wstring Profile::GetProfile(int theProfile)
{
    if ((theProfile < 0) || (theProfile >= (int) mProfileList.size()))
        return L"";

    return mProfileList[theProfile];
}

static std::string ToUserDirectoryName(const std::wstring& theString)
{
    std::string aString = ToString(theString);

    for (int i = 0; i < (int) aString.length(); i++)
    {
        char c = aString[i];
        if ((c != ' ') && (c < 'A') && ((c < '0') || (c > '9')))
            aString[i] = '_';
    }

    return aString;
}

std::string Profile::GetProfileDir(const SexyString& theProfileName)
{
    std::string aDir = GetAppDataFolder() + "users\\" + ToUserDirectoryName(theProfileName);

    if (theProfileName.empty())
        aDir = GetAppDataFolder() + "users\\_temp";

    return aDir;
}

bool Profile::HasClearedTutorial(int tutorialId)
{
    return (mTutorialFlags & (1 << tutorialId)) != 0;
}

void Profile::SetTutorialCleared(int tutorialId, bool cleared)
{
    if (cleared)
        mTutorialFlags |= 1 << tutorialId;
    else
        mTutorialFlags &= ~(1 << tutorialId);
}
