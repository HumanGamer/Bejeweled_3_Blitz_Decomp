#include "Bej3Dialog.h"

#include "Bej3App.h"
#include "Bej3Button.h"
#include "DialogButton.h"
#include "Image.h"
#include "Resources.h"
#include "SexyMatrix.h"
#include "Tooltip.h"
#include "Utils.h"
#include "WidgetManager.h"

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

Bej3Dialog::~Bej3Dialog() = default;

int Bej3Dialog::GetPreferredHeight(int theWidth)
{
    return S(20) + Dialog::GetPreferredHeight(theWidth);
}

void Bej3Dialog::Draw(Graphics *g)
{
    Dialog::Draw(g);
}

void Bej3Dialog::Update()
{
    Dialog::Update();

    if (!mScale.HasBeenTriggered())
        MarkDirty();

    if (mScale.IncInVal() != 0 || mScale.mRamp == CurvedVal::RAMP_LINEAR)
    {
        if (mScale.mRamp == CurvedVal::RAMP_CURVEDATA)
            SetChildrenMouseVisible(false);
    }
    else if (mScale.GetOutVal() == 0.0)
    {
        gApp->KillDialog(this);
    }
    else if (mScale.GetOutVal() == 1.0)
    {
        SetChildrenMouseVisible(true);
        mWidgetManager->RehupMouse();
    }
}

void Bej3Dialog::KeyDown(KeyCode theKey)
{
    if (theKey == KEYCODE_ESCAPE && mCanEscape)
    {
        if (mNoButton != nullptr)
            mNoButton->mButtonListener->ButtonDepress(mNoButton->mId);
        else if (mYesButton != nullptr)
            mYesButton->mButtonListener->ButtonDepress(mYesButton->mId);
    }
}

void Bej3Dialog::MouseDown(int x, int y, int theBtnNum, int theClickCount)
{
    if (!mScale.IsDoingCurve() && mAllowDrag)
        Dialog::MouseDown(x, y, theBtnNum, theClickCount);
}

void Bej3Dialog::ButtonPress(int theId)
{
    if (!mIsKilling)
    {
        gApp->PlaySample(SOUND_BUTTON_PRESS, 0, 1.0, 0.0);
        Dialog::ButtonPress(theId);
    }
}

void Bej3Dialog::ButtonDepress(int theId)
{
    if (!mIsKilling)
    {
        gApp->PlaySample(SOUND_BUTTON_RELEASE, 0, 1.0, 0.0);
        Dialog::ButtonDepress(theId);
    }
}

void Bej3Dialog::Kill()
{
    if (!mIsKilling)
    {
        mIsKilling = true;

        double outVal = mScale.GetOutVal();
        mScale.SetCurve("b+0,1,0.05,1,~###         ~#A5t");
        mScale.mOutMax = outVal;
    }
}

void Bej3Dialog::PreDraw(Graphics *g)
{
    mWidgetManager->FlushDeferredOverlayWidgets(mFlushPriority);

    Graphics3D* g3D = nullptr;
    if (g != nullptr)
        g3D = g->Get3D();

    if (mScale.GetOutVal() != 1.0 && g3D != nullptr)
    {
        SexyTransform2D transform;
        transform.Translate(gApp->mScreenBounds.mX - (mWidth / 2 + mX), -mY - mHeight / 2);
        transform.Scale(mScale.GetOutVal(), mScale.GetOutVal());
        transform.Translate(mWidth / 2 + mX - gApp->mScreenBounds.mX, mHeight / 2 + mY);

        g3D->PushTransform(transform);
    }

    Utils::SetFontLayerColor((ImageFont*)mHeaderFont, "OUTLINE", Color(64, 0, 32));
    Utils::SetFontLayerColor((ImageFont*)mHeaderFont, "GLOW", Color(224, 64, 160));

    Utils::SetFontLayerColor((ImageFont*)FONT_DIALOG_BUTTONS, "OUTLINE", Color(64, 0, 32));
    Utils::SetFontLayerColor((ImageFont*)FONT_DIALOG_BUTTONS, "GLOW", Color(224, 64, 160));
}

void Bej3Dialog::DrawAll(ModalFlags *theFlags, Graphics *g)
{
    PreDraw(g);
    WidgetContainer::DrawAll(theFlags, g);
    Graphics3D* g3D = nullptr;
    if (g != nullptr)
        g3D = g->Get3D();

    if (mScale.GetOutVal() != 1.0 && g3D != nullptr)
        g3D->PopTransform();
}

void Bej3Dialog::SetChildrenMouseVisible(bool isVisible)
{
    WidgetList::iterator anItr = mWidgets.begin();
    while (anItr != mWidgets.end())
    {
        Widget* aWidget = *anItr;

        aWidget->mMouseVisible = isVisible;
        ++anItr;
    }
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

Bej3DialogButton::~Bej3DialogButton() = default;

void Bej3DialogButton::DrawAll(ModalFlags *theFlags, Graphics *g)
{
    g->SetColor(Color(255, 255, 255, mAlpha * 255));
    g->PushColorMult();
    WidgetContainer::DrawAll(theFlags, g);
    g->PopColorMult();
}

void Bej3DialogButton::Update()
{
    ButtonWidget::Update();
    if (mIsOver && !mTooltip.empty())
    {
        gApp->mTooltipManager->RequestTooltip(
            this,
            mTooltipHeader,
            _S("^FFAACC^") + mTooltip,
            Point(mX + mWidth / 2, mY),
            S(400),
            TooltipManager::TOOLTIP_ARROW_DOWN,
            10);
    }
}

void Bej3DialogButton::MouseEnter()
{
    ButtonWidget::MouseEnter();
    gApp->PlaySample(SOUND_BUTTON_MOUSEOVER, 0, 1.0, 0.0);
}

void Bej3DialogButton::MouseLeave()
{
    ButtonWidget::MouseLeave();
    gApp->PlaySample(SOUND_BUTTON_MOUSELEAVE, 0, 1.0, 0.0);

    gApp->mPauseFrames = -10;
}
