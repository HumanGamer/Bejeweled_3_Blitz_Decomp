#include "HelpDialog.h"

#include "Bej3App.h"
#include "Resources.h"

using namespace Sexy;

HelpDialog::HelpDialog(bool showCheckbox)
    : Bej3Dialog(IMAGE_DIALOG_BACKGROUND, nullptr, DIALOG_HELP, true, _S("HOW TO PLAY"), _S(""), _S(""), BUTTONS_NONE)
{
    // TODO: Implement

    Bej3DialogButton* theButton = NewButton(ID_OK, S(320), this, nullptr);
    theButton->Move(mWidth / 2 - S(160), mHeight - S(130));

    mShowCheckbox = showCheckbox;

    if (showCheckbox)
        theButton->mLabel = _S("START GAME");
    else
        theButton->mLabel = _S("CLOSE");

    // TODO: Implement
}
