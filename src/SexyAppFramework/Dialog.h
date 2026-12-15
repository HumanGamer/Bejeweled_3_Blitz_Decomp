#pragma once

#include "ButtonListener.h"
#include "Common.h"
#include "Widget.h"

namespace Sexy
{
    class Font;
    class DialogButton;
    class DialogListener;
    class Image;

    class Dialog : public Widget, public ButtonListener
    {
    public:
        enum
        {
            BUTTONS_NONE,
            BUTTONS_YES_NO,
            BUTTONS_OK_CANCEL,
            BUTTONS_FOOTER,
        };

        enum
        {
            ID_YES		= 1000,
            ID_NO		= 1001,
            ID_OK		= 1000,
            ID_CANCEL	= 1001,
            ID_FOOTER	= 1000
        };

        DialogListener* mDialogListener;
        Image* mComponentImage;
        DialogButton* mYesButton;
        DialogButton* mNoButton;
        int mNumButtons;

        SexyString mDialogHeader;
        SexyString mDialogFooter;
        SexyString mDialogLines;

        int mButtonMode;
        Font* mHeaderFont;
        Font* mLinesFont;
        int mTextAlign;
        int mLineSpacingOffset;
        int mButtonHeight;
        Insets mBackgroundInsets;
        Insets mContentInsets;
        int mSpaceAfterHeader;
        bool mDragging;
        int mDragMouseX;
        int mDragMouseY;
        int mId;
        bool mIsModal;
        int mResult;

        int mButtonHorzSpacing;
        int mButtonSidePadding;

    public:
        // TODO: Implement

    public:
        Dialog(Image* theComponentImage, Image* theButtonComponentImage, int theId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode); //UNICODE

        virtual ~Dialog();

        // TODO: Implement

        virtual int GetPreferredHeight(int theWidth);

        // TODO: Implement

        virtual	bool IsModal();
    };
}
