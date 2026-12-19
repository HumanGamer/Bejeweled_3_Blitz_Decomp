#include "NewUserDialog.h"

#include "Resources.h"

#include "Bej3App.h"
#include "EditWidget.h"
#include "Font.h"
#include "Graphics.h"
#include "Image.h"

using namespace Sexy;

NewUserDialog::NewUserDialog(bool doButtons, bool isRename)
    : Bej3Dialog(IMAGE_DIALOG_BACKGROUND, IMAGE_DIALOG_BUTTON,
        isRename ? DIALOG_RENAME_USER : DIALOG_NEW_USER, true,
        isRename ? _S("RENAME USER") : _S("NEW USER"),
        _S(""), _S(""), doButtons ? BUTTONS_OK_CANCEL : BUTTONS_NONE)
{
    mNameWidget = new EditWidget(1, this);
    mNameWidget->SetFont(FONT_DIALOG_SMALL_TEXT);
    mNameWidget->SetColor(0, Color(0, 0, 0, 0));
    mNameWidget->SetColor(1, Color(0, 0, 0, 0));
    mNameWidget->SetColor(2, Color::White);
    mNameWidget->SetColor(3, Color::White);
    mNameWidget->SetColor(4, Color::Black);
    mNameWidget->mMaxPixels = S(500);
    mNameWidget->mCursorOffset = -5;
    AddWidget(mNameWidget);

    mHasForcedUppercase = false;
}

NewUserDialog::~NewUserDialog()
{
    RemoveAllWidgets(true);
}

int NewUserDialog::GetPreferredHeight(int theWidth)
{
    return S(430);
}

void NewUserDialog::Resize(int theX, int theY, int theWidth, int theHeight)
{
    Dialog::Resize(theX, theY, theWidth, theHeight);

    mNameWidget->Resize(theWidth / 2 - mNameWidget->mMaxPixels / 2,
                        S(210),
                        mNameWidget->mMaxPixels,
                        S(60));
}

void NewUserDialog::Draw(Graphics *g)
{
    Dialog::Draw(g);
    g->SetFont(FONT_DIALOG_SMALL_TEXT);
    g->SetColor(Color::Black);

    SexyString aText;
    if (mId == DIALOG_RENAME_USER)
        aText = _S("Enter your new name:");
    else
        aText = _S("Enter your name:");

    Rect aRect;
    aRect.mX = S(50);
    aRect.mY = mNameWidget->mY - S(80);
    aRect.mWidth = mWidth - S(100);
    aRect.mHeight = mHeight;
    g->WriteWordWrapped(aRect, aText, -1, 0);

    aRect.mX = mWidth / 2 - S(270);
    aRect.mY = mNameWidget->mY - S(5);
    aRect.mWidth = S(540);
    aRect.mHeight = IMAGE_DIALOG_EDITBOX->GetHeight();
    g->DrawImageBox(aRect, IMAGE_DIALOG_EDITBOX);
}

SexyString NewUserDialog::GetName()
{
    return mNameWidget->mString;
}

bool NewUserDialog::AllowChar(int theId, SexyChar theChar)
{
    // Reject characters the name widget's font has no glyph for
    if (mNameWidget->mFont->CharWidth(theChar) == 0)
        return false;

    // Build the allowed set: a-z, A-Z (interleaved), 0-9, space
    std::vector<char> aValidChars;
    for (char c = 'a'; c <= 'z'; ++c)
    {
        aValidChars.push_back(c);
        aValidChars.push_back(c - 32);   // uppercase
    }
    for (char c = '0'; c <= '9'; ++c)
        aValidChars.push_back(c);
    aValidChars.push_back(' ');

    for (int i = 0; i < (int)aValidChars.size(); i++)
    {
        if (aValidChars[i] == theChar)
            return true;
    }

    return false;
}

bool NewUserDialog::AllowText(int theId, const SexyString &theText)
{
    // Uppercase the first character the first time the name is a single character
    if (theText.length() == 1 && !mHasForcedUppercase)
    {
        mNameWidget->mString[0] = toupper(mNameWidget->mString[0]);
        mHasForcedUppercase = true;
    }

    // Build the allowed set: a-z, A-Z (interleaved), 0-9, space
    SexyString aValidChars;
    for (wchar_t c = L'a'; c <= L'z'; ++c)
    {
        aValidChars.insert(aValidChars.end(), c);
        aValidChars.insert(aValidChars.end(), (wchar_t)(c - 32));   // uppercase
    }
    for (wchar_t c = L'0'; c <= L'9'; ++c)
        aValidChars.insert(aValidChars.end(), c);
    aValidChars.insert(aValidChars.end(), L' ');

    for (int i = 0; i < (int)theText.length(); i++)
    {
        wchar_t aChar = theText[i];

        // Characters already present in the original name are always allowed
        if (mOrigString.find(aChar) != SexyString::npos)
            continue;

        if (aValidChars.find(aChar) == SexyString::npos)
            return false;

        // Reject glyphs the edit widget's font can't render
        if (mNameWidget->mFont->CharWidth(aChar) == 0)
            return false;
    }

    return true;
}

void NewUserDialog::EditWidgetText(int theId, const SexyString &theString)
{
    ButtonDepress(ID_OK);
}
