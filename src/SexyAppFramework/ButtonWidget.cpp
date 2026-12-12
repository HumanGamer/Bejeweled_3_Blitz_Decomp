#include "ButtonWidget.h"

#include "ButtonListener.h"
#include "Font.h"

using namespace Sexy;

static int gButtonWidgetColors[][3] = {
    {0, 0, 0},
    {0, 0, 0},
    {0, 0, 0},
    {255, 255, 255},
    {132, 132, 132},
    {212, 212, 212}};

ButtonWidget::ButtonWidget(int theId, ButtonListener *theButtonListener)
{
    mId = theId;
    mFont = nullptr;
    mLabelJustify = BUTTON_LABEL_CENTER;
    mButtonImage = nullptr;
    mIconImage = nullptr;
    mOverImage = nullptr;
    mDownImage = nullptr;
    mDisabledImage = nullptr;
    mInverted = false;
    mBtnNoDraw = false;
    mFrameNoDraw = false;
    mButtonListener = theButtonListener;
    mHasAlpha = true;

    mOverAlpha = 0;
    mOverAlphaSpeed = 0;
    mOverAlphaFadeInSpeed = 0;

    mLabelOffsetX = 0;
    mLabelOffsetY = 0;

    SetColors(gButtonWidgetColors, NUM_COLORS);
}

ButtonWidget::~ButtonWidget()
{
    delete mFont;
}
