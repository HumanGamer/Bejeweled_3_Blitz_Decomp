#include "Widget.h"

#include "Font.h"
#include "Graphics.h"
#include "SexyAppBase.h"
#include "WidgetManager.h"

using namespace Sexy;

bool Widget::mWriteColoredString = true;

Widget::Widget()
{
    mWidgetManager = nullptr;
    mVisible = true;
    mDisabled = false;
    mIsDown = false;
    mIsOver = false;
    mDoFinger = false;
    mMouseVisible = true;
    mHasFocus = false;
    mHasTransparencies = false;
    mWantsFocus = false;
    mTabPrev = nullptr;
    mTabNext = nullptr;
}

Widget::~Widget()
{
	mColors.clear();
}

void Widget::WidgetRemovedHelper()
{
	// TODO: Copied from PopcapFramework 1.34, needs to be verified against decomp

    if (mWidgetManager == nullptr)
        return;

    // Call RemovedFromManager on all child widgets and disable them and stuff like that
    for (WidgetList::iterator aWidgetItr = mWidgets.begin(); aWidgetItr != mWidgets.end(); ++aWidgetItr)
    {
        Widget *aWidget = *aWidgetItr;
        aWidget->WidgetRemovedHelper();
    }

    mWidgetManager->DisableWidget(this);

    PreModalInfoList::iterator anItr = mWidgetManager->mPreModalInfoList.begin();
    while (anItr != mWidgetManager->mPreModalInfoList.end())
    {
        PreModalInfo* aPreModalInfo = &(*anItr);
        if (aPreModalInfo->mPrevBaseModalWidget == this)
            aPreModalInfo->mPrevBaseModalWidget = NULL;
        if (aPreModalInfo->mPrevFocusWidget == this)
            aPreModalInfo->mPrevFocusWidget = NULL;
        ++anItr;
    }

    RemovedFromManager(mWidgetManager);
    MarkDirtyFull(this);

    mWidgetManager = NULL;
}

void Widget::OrderInManagerChanged() {}

void Widget::SetVisible(bool isVisible)
{
    if (mVisible == isVisible)
        return;

    mVisible = isVisible;

    if (mVisible)
        MarkDirty();
    else
        MarkDirtyFull();

    if (mWidgetManager != nullptr)
        mWidgetManager->RehupMouse();
}

void Widget::SetColors(int theColors[][3], int theNumColors)
{
    mColors.clear();

    for (int i = 0; i < theNumColors; i++)
        SetColor(i, Color(theColors[i][0], theColors[i][1], theColors[i][2]));
    MarkDirty();
}

void Widget::SetColors(int theColors[][4], int theNumColors)
{
    mColors.clear();

    for (int i = 0; i < theNumColors; i++)
        SetColor(i, Color(theColors[i][0], theColors[i][1], theColors[i][2], theColors[i][3]));

    MarkDirty();
}

void Widget::SetColor(int theIdx, const Color& theColor)
{
    if (theIdx >= (int)mColors.size())
        mColors.resize(theIdx + 1);

    mColors[theIdx] = theColor;
    MarkDirty();
}

const Color& Widget::GetColor(int theIdx)
{
    static Color aColor;
    if (theIdx < (int) mColors.size())
        return mColors[theIdx];
    return aColor;
}

Color Widget::GetColor(int theIdx, const Color& theDefaultColor)
{
    if (theIdx < (int) mColors.size())
        return mColors[theIdx];
    return theDefaultColor;
}

void Widget::SetDisabled(bool isDisabled)
{
    if (mDisabled == isDisabled)
        return;

    mDisabled = isDisabled;

    if ((isDisabled) && (mWidgetManager != nullptr))
        mWidgetManager->DisableWidget(this);

    MarkDirty();

    // Incase a widget is enabled right under our cursor
    if ((!isDisabled) && (mWidgetManager != nullptr) && (Contains(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY)))
        mWidgetManager->MousePosition(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY);
}

void Widget::ShowFinger(bool on)
{
    if (mWidgetManager == nullptr)
        return;

    if (on)
        mWidgetManager->mApp->SetCursor(CURSOR_HAND);
    else
        mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
}

void Widget::Resize(int theX, int theY, int theWidth, int theHeight)
{
	// TODO: Copied from PopcapFramework 1.34, needs to be verified against decomp

    if (mX == theX && mY == theY && mWidth == theWidth && mHeight == theHeight)
        return;

    // Mark everything dirty that is over or under the old position
    MarkDirtyFull();

    mX = theX;
    mY = theY;
    mWidth = theWidth;
    mHeight = theHeight;

    // Mark things dirty that are over the new position
    MarkDirty();

    if (mWidgetManager != nullptr)
        mWidgetManager->RehupMouse();
}

void Widget::Resize(const Rect &theRect)
{
	Resize(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Widget::Move(int theNewX, int theNewY)
{
	Resize(theNewX, theNewY, mWidth, mHeight);
}

bool Widget::WantsFocus()
{
    return mWantsFocus;
}

void Widget::Draw(Graphics *g) {} // Already translated

void Widget::DrawOverlay(Graphics *g) {}

void Widget::DrawOverlay(Graphics *g, int thePriority)
{
    DrawOverlay(g);
}

void Widget::Update()
{
    WidgetContainer::Update();
}

void Widget::UpdateF(float theFrac) {}

void Widget::GotFocus()
{
    mHasFocus = true;
}

void Widget::LostFocus()
{
    mHasFocus = false;
}

void Widget::KeyChar(SexyChar theChar) {}

void Widget::KeyDown(KeyCode theKey)
{
    if (theKey == KEYCODE_TAB)
    {
        if (mWidgetManager->mKeyDown[KEYCODE_SHIFT])
        {
            if (mTabPrev != nullptr)
                mWidgetManager->SetFocus(mTabPrev);
        }
        else
        {
            if (mTabNext != nullptr)
                mWidgetManager->SetFocus(mTabNext);
        }
    }
}

void Widget::KeyUp(KeyCode theKey) {}

void Widget::MouseEnter() {}

void Widget::MouseLeave() {}

void Widget::MouseMove(int x, int y) {}

void Widget::MouseDown(int x, int y, int theClickCount)
{
    if (theClickCount == 3)
        MouseDown(x, y, 2, 1);
    else if (theClickCount >= 0)
        MouseDown(x, y, 0, theClickCount);
    else
        MouseDown(x, y, 1, -theClickCount);
}

void Widget::MouseDown(int x, int y, int theBtnNum, int theClickCount) {}

void Widget::MouseUp(int x, int y) {}

void Widget::MouseUp(int x, int y, int theLastDownButtonId)
{
    MouseUp(x, y);

    if (theLastDownButtonId == 3)
        MouseUp(x, y, 2, 1);
    else if (theLastDownButtonId >= 0)
        MouseUp(x, y, 0, theLastDownButtonId);
    else
        MouseUp(x, y, 1, -theLastDownButtonId);
}

void Widget::MouseUp(int x, int y, int theBtnNum, int theClickCount) {}

void Widget::MouseDrag(int x, int y) {}

void Widget::MouseWheel(int theDelta) {}

bool Widget::IsPointVisible(int x, int y)
{
    return true;
}

Rect Widget::WriteCenteredLine(Graphics *g, int anOffset, const SexyString &theLine)
{
    Font* aFont = g->GetFont();
    int aWidth = aFont->StringWidth(theLine);
    int aX = (mWidth - aWidth) / 2;

    g->DrawString(theLine, aX, anOffset);

    return Rect(aX, anOffset - aFont->GetAscent(), aWidth, aFont->GetHeight());
}

Rect Widget::WriteCenteredLine(Graphics *g, int anOffset, const SexyString &theLine, Color theColor1, Color theColor2, const Point &theShadowOffset)
{
    Font* aFont = g->GetFont();
    int aWidth = aFont->StringWidth(theLine);
    int aX = (mWidth - aWidth) / 2;

    g->SetColor(theColor2);
    g->DrawString(theLine, (mWidth - aWidth)/2 + theShadowOffset.mX, anOffset + theShadowOffset.mY);

    g->SetColor(theColor1);
    g->DrawString(theLine, (mWidth - aWidth)/2, anOffset);

    // account for shadow in position and size
    return Rect(
        aX + min(0,theShadowOffset.mX),
        anOffset - aFont->GetAscent() + min(0,theShadowOffset.mY),
        aWidth + abs(theShadowOffset.mX),
        aFont->GetHeight() + abs(theShadowOffset.mY));
}

int Widget::WriteString(Graphics *g, const SexyString &theString, int theX, int theY, int theWidth, int theJustification, bool drawString, int theOffset, int theLength)
{
    bool oldColored = g->mWriteColoredString;
    g->mWriteColoredString = mWriteColoredString;
    int aXOffset = g->WriteString(theString,theX,theY,theWidth,theJustification,drawString,theOffset,theLength);
    g->mWriteColoredString = oldColored;

    return aXOffset;
}

int	Widget::WriteWordWrapped(Graphics* g, const Rect& theRect, const SexyString& theLine, int theLineSpacing, int theJustification)
{
    bool oldColored = g->mWriteColoredString;
    g->mWriteColoredString = mWriteColoredString;
    int aReturn = g->WriteWordWrapped(theRect,theLine,theLineSpacing,theJustification);
    g->mWriteColoredString = oldColored;

    return aReturn;
}

int Widget::GetWordWrappedHeight(Graphics *g, int theWidth, const SexyString &theLine, int aLineSpacing)
{
    return g->GetWordWrappedHeight(theWidth, theLine, aLineSpacing);
}

bool Widget::Contains(int theX, int theY)
{
    return ((theX >= mX) && (theX < mX + mWidth) &&
            (theY >= mY) && (theY < mY + mHeight));
}

Rect Widget::GetInsetRect()
{
    return Rect(mX + mMouseInsets.mLeft, mY + mMouseInsets.mTop,
                         mWidth - mMouseInsets.mLeft - mMouseInsets.mRight,
                         mHeight - mMouseInsets.mTop - mMouseInsets.mBottom);
}

void Widget::DeferOverlay(int thePriority)
{
    mWidgetManager->DeferOverlay(this, thePriority);
}

void Widget::KeyMessageRaw(HWND hwnd, uint message, unsigned long long wparam, long long lparam)
{
    // Empty...
}
