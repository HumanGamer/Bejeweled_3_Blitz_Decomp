#include "Bej3Dialog.h"

#include "Bej3App.h"
#include "Bej3Button.h"
#include "DialogButton.h"
#include "Image.h"
#include "Resources.h"
#include "Utils.h"

using namespace Sexy;

Bej3Dialog::Bej3Dialog(Image *theComponentImage, Image *theButtonComponentImage, int theId, bool isModal, const SexyString &theDialogHeader, const SexyString &theDialogLines, const SexyString &theDialogFooter, int theButtonMode)
    : Dialog(theComponentImage, theButtonComponentImage, theId, isModal, theDialogHeader, theDialogLines, theDialogFooter, theButtonMode)
{
    mZOrder = 3;
    mFlushPriority = -1;
    mClip = false;
    mIsKilling = false;
    mCanEscape = false;
    mAllowDrag = true;

    SetColor(0, Color(255, 255, 255));
    SetColor(1, Color(0, 0, 0));

    mSpaceAfterHeader = S(45);
    mContentInsets = Insets(S(90), S(22), S(90), S(45));
    mButtonHorzSpacing = S(10);
    mButtonSidePadding = S(25);
    mLineSpacingOffset = S(-6);

    SetHeaderFont(FONT_DIALOG_HEADER);
    SetLinesFont(FONT_DIALOG_SMALL_TEXT);
    SetButtonFont(FONT_DIALOG_BUTTONS);

    if (mYesButton != nullptr)
    {
        Bej3DialogButton* yesButton = NewButton(mYesButton->mId, 0, this, theButtonComponentImage);
        yesButton->mLabel = mYesButton->mLabel;

        if (mYesButton != nullptr)
        {
            if (mYesButton->mParent != nullptr)
                mYesButton->mParent->RemoveWidget(mYesButton);
            gApp->SafeDeleteWidget(mYesButton);
            mYesButton = nullptr;
        }

        mYesButton = yesButton;
        AddWidget(mYesButton);
    }

    if (mNoButton != nullptr)
    {
        Bej3DialogButton* noButton = NewButton(mNoButton->mId, 0, this, theButtonComponentImage);
        noButton->mLabel = mNoButton->mLabel;

        if (mNoButton != nullptr)
        {
            if (mNoButton->mParent != nullptr)
                mNoButton->mParent->RemoveWidget(mNoButton);
            gApp->SafeDeleteWidget(mNoButton);
            mNoButton = nullptr;
        }

        mNoButton = noButton;
        AddWidget(mNoButton);
    }

    mScale.SetCurve("b+0,2,0.033333,1,####        cY### >P###");
}

Bej3DialogButton *Bej3Dialog::NewButton(int theId, int theWidth, ButtonListener *theListener, Image *theButtonImage)
{
    Image* btnImage = theButtonImage;
    if (btnImage == nullptr)
        btnImage = IMAGE_DIALOG_BUTTON;

    Bej3DialogButton* result = new Bej3DialogButton(btnImage, theId, theListener);

    result->Resize(0, 0, theWidth, btnImage->GetCelHeight());
    result->mOverAlphaSpeed = 0.1;
    result->mHasAlpha = true;
    result->mDoFinger = true;
    result->mOverAlphaFadeInSpeed = 0.2;
    result->mComponentImage = btnImage;
    result->SetFont(FONT_DIALOG_BUTTONS);

    Utils::SetFontLayerColor((ImageFont*)result->mFont, "Main", Color(255, 255, 255, 230));

    AddWidget(result);

    return result;
}

Bej3DialogButton::Bej3DialogButton(Image* theComponentImage, int theId, ButtonListener* theListener, Image* theButtonImage)
    : DialogButton(theComponentImage, theId, theListener)
{
    mAlpha = 1.0;
}
