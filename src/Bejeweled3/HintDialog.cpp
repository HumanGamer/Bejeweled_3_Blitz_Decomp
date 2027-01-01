#include "HintDialog.h"

#include "Bej3App.h"
#include "Board.h"
#include "Checkbox.h"
#include "Graphics.h"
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
    mNoHintsCheckbox = new Checkbox(IMAGE_DIALOG_CHECKBOX_BLANK, IMAGE_DIALOG_CHECKBOX_CHECKED, 0, this);
    mNoHintsCheckbox->Resize(0, 0, IMAGE_DIALOG_CHECKBOX_CHECKED->GetWidth(), IMAGE_DIALOG_CHECKBOX_CHECKED->GetHeight());
    mNoHintsCheckbox->mChecked = false;
    AddWidget(mNoHintsCheckbox);

    mYesButton->mLabel = _S("OK");
    mNoButton->mLabel = _S("REPLAY");
    mDialogListener = gApp->mBoard;
}

HintDialog::~HintDialog()
{
    RemoveAllWidgets(true);
}

void HintDialog::Draw(Graphics *g)
{
    Bej3Dialog::Draw(g);

    g->SetFont(FONT_TOOLTIP_BOLD);
    g->SetColor(Color(128, 64, 0, 128));
    g->WriteString(_S("Disable Hints"), mWidth / 2 + S(15), mHeight - S(160));
    g->SetColor(Color::White);
}

int HintDialog::GetPreferredHeight(int theWidth)
{
    int aHeight = Bej3Dialog::GetPreferredHeight(theWidth) + S(50);
    mNoHintsCheckbox->Move(theWidth / 2 - S(125), aHeight - S(190));
    return aHeight;
}
