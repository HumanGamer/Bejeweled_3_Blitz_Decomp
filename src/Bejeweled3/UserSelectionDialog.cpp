#include "UserSelectionDialog.h"

#include "Bej3App.h"
#include "Resources.h"

using namespace Sexy;

UserSelectionDialog::UserSelectionDialog()
    : Bej3Dialog(IMAGE_DIALOG_BACKGROUND, IMAGE_DIALOG_BUTTON, DIALOG_USER_SELECTION, true, _S("SELECT A USER"), _S(""), _S(""), BUTTONS_OK_CANCEL)
{
    // TODO: Implement
}

UserSelectionDialog::~UserSelectionDialog()
{
    RemoveAllWidgets(true, true);
}

void UserSelectionDialog::ClearUserList()
{
    // TODO: Implement
}

void UserSelectionDialog::AddUser(const SexyString &name)
{
    // TODO: Implement
}

void UserSelectionDialog::SetCurrentUser(const SexyString &name)
{
    // TODO: Implement
}
