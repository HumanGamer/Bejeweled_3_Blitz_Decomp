#include "FBWelcomeDialog.h"

#include "Bej3App.h"
#include "Bej3Button.h"
#include "ButtonWidget.h"
#include "DialogListener.h"
#include "Graphics.h"
#include "Image.h"
#include "Resources.h"
#include "SexyMatrix.h"

using namespace Sexy;

FBWelcomeDialog::FBWelcomeDialog()
    : Bej3Dialog(IMAGE_DIALOG_BACKGROUND, IMAGE_DIALOG_BUTTON,
                 DIALOG_FB_WELCOME, true, _S("WELCOME NEW USER"), _S(""), _S(""), BUTTONS_NONE)
{
    mButtonFlash.SetCurve("b;0,1,0.013333,1,#2%T         ~~###");
    mButtonFlash.SetMode(CurvedVal::MODE_REPEAT);
}

FBWelcomeDialog::~FBWelcomeDialog()
{
    RemoveAllWidgets(true);
}

int FBWelcomeDialog::GetPreferredHeight(int theWidth)
{
    return 690;
}

void FBWelcomeDialog::AddedToManager(WidgetManager *theWidgetManager)
{
    WidgetContainer::AddedToManager(theWidgetManager);

    // Facebook button
    Bej3Button* aFBButton = new Bej3Button(0, this);
    aFBButton->mButtonImage = IMAGE_DIALOG_FACEBOOK_BUTTON;
    aFBButton->mNormalRect  = IMAGE_DIALOG_FACEBOOK_BUTTON->GetCelRect(0);
    aFBButton->mOverRect    = IMAGE_DIALOG_FACEBOOK_BUTTON->GetCelRect(1);
    aFBButton->mDownRect    = IMAGE_DIALOG_FACEBOOK_BUTTON->GetCelRect(2);
    aFBButton->mOverAlphaSpeed       = 0.1;
    aFBButton->mOverAlphaFadeInSpeed = 0.2;
    aFBButton->mHasAlpha  = true;
    aFBButton->mDoFinger  = true;
    aFBButton->mLabelOffsetY = S(-3);
    aFBButton->Resize(S(ImgXOfs(IMAGE_DIALOG_FACEBOOK_BUTTON_ID)),
                      S(ImgYOfs(IMAGE_DIALOG_FACEBOOK_BUTTON_ID)),
                      IMAGE_DIALOG_FACEBOOK_BUTTON->GetCelWidth(),
                      IMAGE_DIALOG_FACEBOOK_BUTTON->GetCelHeight());
    aFBButton->Move(mWidth / 2 - S(210),
                    S(270));
    AddWidget(aFBButton);

    // Offline button
    Bej3Button* anOfflineButton = new Bej3Button(ID_YES, this);
    anOfflineButton->mButtonImage = IMAGE_DIALOG_OFFLINE_BUTTON;
    anOfflineButton->mNormalRect  = IMAGE_DIALOG_OFFLINE_BUTTON->GetCelRect(0);
    anOfflineButton->mOverRect    = IMAGE_DIALOG_OFFLINE_BUTTON->GetCelRect(1);
    anOfflineButton->mDownRect    = IMAGE_DIALOG_OFFLINE_BUTTON->GetCelRect(2);
    anOfflineButton->mOverAlphaSpeed       = 0.1;
    anOfflineButton->mOverAlphaFadeInSpeed = 0.2;
    anOfflineButton->mHasAlpha  = true;
    anOfflineButton->mDoFinger  = true;
    anOfflineButton->mLabelOffsetY = S(-3);
    anOfflineButton->Resize(S(ImgXOfs(IMAGE_DIALOG_OFFLINE_BUTTON_ID)),
                            S(ImgYOfs(IMAGE_DIALOG_OFFLINE_BUTTON_ID)),
                            IMAGE_DIALOG_OFFLINE_BUTTON->GetCelWidth(),
                            IMAGE_DIALOG_OFFLINE_BUTTON->GetCelHeight());
    anOfflineButton->Move(mWidth / 2 - S(120),
                          S(460));
    AddWidget(anOfflineButton);
}

void FBWelcomeDialog::Resize(int theX, int theY, int theWidth, int theHeight)
{
    Dialog::Resize(theX, theY, theWidth, theHeight);
}

void FBWelcomeDialog::ButtonDepress(int theId)
{
    Bej3Dialog::ButtonDepress(theId);

    if (theId != ID_YES)
    {
        mDialogListener->DialogButtonDepress(mId, theId);
    }
}

void FBWelcomeDialog::Draw(Graphics *g)
{
    Dialog::Draw(g);

    g->SetFont(FONT_DIALOG_SMALL_TEXT);
    g->SetColor(Color::White);

    Rect rect;
    rect.mX = S(250);
    rect.mY = S(130);
    rect.mWidth = mWidth - S(410);
    rect.mHeight = mHeight;

    g->WriteWordWrapped(rect, _S("Click the button below to sign in to your Facebook account and play with your friends."));

    g->DrawImage(IMAGE_OR, mWidth / 2 - IMAGE_OR->GetWidth() / 2, S(400));
    g->DrawImage(IMAGE_DIALOG_FACEBOOK_ICON, S(95), S(125));

    Transform transform;
    transform.Scale(mButtonFlash.GetOutVal() * 0.1 + 1.0, mButtonFlash.GetOutVal() * 0.5 + 1.0);

    g->SetColorizeImages(true);

    g->SetColor(Color(255, 255, 255, 255.0 - mButtonFlash.GetOutVal() * 255.0));

    g->DrawImageTransform(IMAGE_DIALOG_FB_BUTTON_GLOW,
                          transform,
                          mWidth / 2.0f - S(210.0f) + IMAGE_DIALOG_FACEBOOK_BUTTON->GetCelWidth() / 2.0f,
                          (S(270.0f) + IMAGE_DIALOG_FACEBOOK_BUTTON->GetCelHeight() / 2.0f));

    g->SetColorizeImages(false);
}
