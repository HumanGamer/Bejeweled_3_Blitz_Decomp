#pragma once

#include <Common.h>
#include <Widget.h>

namespace Sexy
{
    class Image;
    class Font;
    class ButtonListener;

    class ButtonWidget : public Widget
    {
    public:
        enum {
            BUTTON_LABEL_LEFT	= -1,
            BUTTON_LABEL_CENTER,
            BUTTON_LABEL_RIGHT
        };
        enum
        {
            COLOR_LABEL,
            COLOR_LABEL_HILITE,
            COLOR_DARK_OUTLINE,
            COLOR_LIGHT_OUTLINE,
            COLOR_MEDIUM_OUTLINE,
            COLOR_BKG,
            NUM_COLORS
        };

        int mId;
        SexyString mLabel;
        int mLabelJustify;
        Font* mFont;
        Image* mButtonImage;
        Image* mIconImage;
        Image* mOverImage;
        Image* mDownImage;
        Image* mDisabledImage;
        Rect mNormalRect;
        Rect mOverRect;
        Rect mDownRect;
        Rect mDisabledRect;

        bool mInverted;
        bool mBtnNoDraw;
        bool mFrameNoDraw;
        ButtonListener* mButtonListener;

        double mOverAlpha;
        double mOverAlphaSpeed;
        double mOverAlphaFadeInSpeed;

        int mLabelOffsetX;
        int mLabelOffsetY;

    public:
        ButtonWidget(int theId, ButtonListener* theButtonListener);
        ~ButtonWidget() override;

        // TODO: Implement
    };
}
