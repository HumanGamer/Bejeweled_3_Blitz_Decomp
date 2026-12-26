#include "HintDialog.h"

#include "Bej3App.h"
#include "Board.h"
#include "Resources.h"

using namespace Sexy;

HintDialog::HintDialog(SexyString theHeader, SexyString theText)
    : Bej3Dialog(IMAGE_DIALOG_BACKGROUND,
                 IMAGE_DIALOG_BUTTON,
                 DIALOG_TUTORIAL,
                 true,
                 theHeader,
                 theText,
                 _S(""),
                 BUTTONS_YES_NO)
{
    // TODO: Implement

    mYesButton->mLabel = _S("OK");
    mNoButton->mLabel = _S("REPLAY");
    mDialogListener = gApp->mBoard;
}
