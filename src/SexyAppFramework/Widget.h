#pragma once

#include "Color.h"
#include "Common.h"
#include "Insets.h"
#include "KeyCodes.h"
#include "WidgetContainer.h"

namespace Sexy
{
    class Widget : public WidgetContainer
    {
    public:
        bool mVisible;
        bool mMouseVisible;
        bool mDisabled;
        bool mHasFocus;
        bool mIsDown;
        bool mIsOver;
        bool mHasTransparencies;
        std::vector<Color> mColors;
        Insets mMouseInsets;
        bool mDoFinger;
        bool mWantsFocus;
        Widget* mTabPrev;
        Widget* mTabNext;

        static bool mWriteColoredString; // controls whether ^color^ works in calls to WriteString

        void WidgetRemovedHelper();

    public:
        Widget();
        virtual ~Widget();

        virtual void OrderInManagerChanged();
	    virtual void SetVisible(bool isVisible);

        virtual void SetColors(int theColors[][3], int theNumColors);
        virtual void SetColors(int theColors[][4], int theNumColors);
        virtual void SetColor(int theIdx, const Color& theColor);
        virtual const Color& GetColor(int theIdx);
        virtual Color GetColor(int theIdx, const Color& theDefaultColor);

        // TODO: Implement

        virtual void SetDisabled(bool isDisabled);
        virtual void ShowFinger(bool on);

        virtual void Resize(int theX, int theY, int theWidth, int theHeight);
        virtual void Resize(const Rect& theRect);
        virtual void Move(int theNewX, int theNewY);
        virtual bool WantsFocus();
	    void Draw(Graphics* g) override; // Already translated
        virtual void DrawOverlay(Graphics* g);
        virtual void DrawOverlay(Graphics* g, int thePriority);
        void Update() override;
        void UpdateF(float theFrac) override;
        virtual void GotFocus();
        virtual void LostFocus();
        virtual void KeyChar(SexyChar theChar);
        virtual void KeyDown(KeyCode theKey);
        virtual void KeyUp(KeyCode theKey);
        virtual void MouseEnter();
        virtual void MouseLeave();
        virtual void MouseMove(int x, int y);
        virtual void MouseDown(int x, int y, int theClickCount);
        virtual void MouseDown(int x, int y, int theBtnNum, int theClickCount);
        virtual void MouseUp(int x, int y);
        virtual void MouseUp(int x, int y, int theLastDownButtonId);
        virtual void MouseUp(int x, int y, int theBtnNum, int theClickCount);
        virtual void MouseDrag(int x, int y);
        virtual void MouseWheel(int theDelta);
	    virtual bool IsPointVisible(int x, int y);

        //////// Helper functions

        virtual Rect WriteCenteredLine(Graphics* g, int anOffset, const SexyString& theLine);
        virtual Rect WriteCenteredLine(Graphics* g, int anOffset, const SexyString& theLine, Color theColor1, Color theColor2, const Point& theShadowOffset = Point(1,2));

        virtual int WriteString(Graphics* g, const SexyString& theString, int theX, int theY, int theWidth = -1, int theJustification = -1, bool drawString = true, int theOffset = 0, int theLength = -1);
        virtual int WriteWordWrapped(Graphics* g, const Rect& theRect, const SexyString& theLine, int theLineSpacing, int theJustification);
        virtual int GetWordWrappedHeight(Graphics* g, int theWidth, const SexyString& theLine, int aLineSpacing);

        // TODO: Implement

        virtual bool Contains(int theX, int theY);
        virtual Rect GetInsetRect();
        void DeferOverlay(int thePriority = 0);

        void KeyMessageRaw(HWND hwnd, uint message, unsigned __int64 wparam, __int64 lparam);
    };
}
