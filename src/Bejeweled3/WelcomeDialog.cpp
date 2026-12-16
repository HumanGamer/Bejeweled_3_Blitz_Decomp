#include "WelcomeDialog.h"

using namespace Sexy;

WelcomeDialog::WelcomeDialog()
    : NewUserDialog(false, false)
{
    mButtonMode = BUTTONS_NONE;
    mDialogHeader = _S("WELCOME NEW USER");
    mButtonFlash.SetCurve("b;0,1,0.013333,1,#2%T         ~~###");
    mButtonFlash.SetMode(CurvedVal::MODE_REPEAT);
}

WelcomeDialog::~WelcomeDialog()
{
    RemoveAllWidgets(true);
}

void WelcomeDialog::AddedToManager(WidgetManager *theWidgetManager)
{
    WidgetContainer::AddedToManager(theWidgetManager);

    // TODO: Implement
}

void WelcomeDialog::Resize(int theX, int theY, int theWidth, int theHeight)
{
    NewUserDialog::Resize(theX, theY, theWidth, theHeight);

    // TODO: Implement
}

void WelcomeDialog::Draw(Graphics *g)
{
    Dialog::Draw(g);

    // TODO: Implement
}
