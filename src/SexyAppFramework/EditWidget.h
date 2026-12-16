#pragma once

#include "Common.h"
#include "Widget.h"

namespace Sexy
{
    class Font;
    class EditListener;

    class EditWidget : public Widget
    {
    public:
        enum
        {
            COLOR_BKG,
            COLOR_OUTLINE,
            COLOR_TEXT,
            COLOR_HILITE,
            COLOR_HILITE_TEXT,
            NUM_COLORS
        };

        int mId;
        SexyString mString;
        SexyString mPasswordDisplayString;
        Font* mFont;

        int mClipInset;
        int mTextInset;
        int mCursorOffset;
        int mHiliteWidthAdd;

        struct WidthCheck
        {
            Font *mFont;
            int mWidth;
        };
        typedef std::list<WidthCheck> WidthCheckList;
        WidthCheckList mWidthCheckList;

        EditListener* mEditListener;
        bool mShowingCursor;
        bool mDrawSelOverride; // set this to true to draw selected text even when not in focus
        bool mHadDoubleClick; // Used to fix a bug with double clicking to hilite a word after the widget manager started calling mouse drag before mouse down/up events
        int mCursorPos;
        int mHilitePos;
        int mBlinkAcc;
        int mBlinkDelay;
        int mLeftPos;
        int mMaxChars;
        int mMaxPixels;
        SexyChar mPasswordChar;

        SexyString mUndoString;
        int mUndoCursor;
        int mUndoHilitePos;
        int mLastModifyIdx;

    protected:
        // TODO: Implement

    public:
        virtual void SetFont(Font* theFont, Font* theWidthCheckFont = nullptr);

        // TODO: Implement

    public:
        EditWidget(int theId, EditListener* theEditListener);
        ~EditWidget() override;
    };
}