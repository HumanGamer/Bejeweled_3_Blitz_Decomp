#pragma once

#include <Common.h>
#include <Dialog.h>

#include "Bej3Dialog.h"
#include "ListListener.h"

namespace Sexy
{
    class ListWidget;
    typedef std::vector<SexyString> SexyStringVector;

    class UserSelectionDialog : public Bej3Dialog, ListListener
    {
    public:
        SexyStringVector mUserList;
        SexyString mCurrentUser;
        ListWidget* mListWidget;
        int mMaxProfiles;
        DialogButton* mRenameUserBtn;
        DialogButton* mDelUserBtn;
        Color mEnabledBtnColor;

    public:
        UserSelectionDialog();
        ~UserSelectionDialog() override;

        // TODO: Implement

        void ClearUserList();
        void AddUser(const SexyString& name);
        void SetCurrentUser(const SexyString& name);
    };
}
