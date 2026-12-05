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

        void WidgetRemovedHelper();

    public:
        Widget();
        virtual ~Widget();

        // TODO: Implement

	    virtual void SetVisible(bool isVisible);

        // TODO: Implement

        virtual void ShowFinger(bool on);

        virtual void Resize(int theX, int theY, int theWidth, int theHeight);
        virtual void Resize(const Rect& theRect);

        // TODO: Implement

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

        // TODO: Implement

        virtual bool Contains(int theX, int theY);
        virtual Rect GetInsetRect();

        void KeyMessageRaw(HWND hwnd, uint message, unsigned __int64 wparam, __int64 lparam);
    };
}
