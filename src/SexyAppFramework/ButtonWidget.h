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
        int mId;
        std::wstring mLabel;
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
        ButtonWidget(int theId, ButtonListener* listener);
        ~ButtonWidget() override;

        // TODO: Implement
    };
}
