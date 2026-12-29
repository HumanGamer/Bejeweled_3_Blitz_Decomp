#pragma once

#include "Common.h"
#include "Widget.h"

namespace Sexy
{
    class Image;
    class CheckboxListener;

    class Checkbox : public Widget
    {
    public:
        CheckboxListener* mListener;
        int mId;
        bool mChecked;
        Image* mUncheckedImage;
        Image* mCheckedImage;
        Rect mCheckedRect;
        Rect mUncheckedRect;
        Color mOutlineColor;
        Color mBkgColor;
        Color mCheckColor;

    public:
	    virtual void SetChecked(bool checked, bool tellListener = true);
        virtual bool IsChecked();

        void MouseDown(int x, int y, int theClickCount) override { Widget::MouseDown(x, y, theClickCount); }
        void MouseDown(int x, int y, int theBtnNum, int theClickCount) override;
        void Draw(Graphics* g) override;

    public:
        Checkbox(Image* theUncheckedImage, Image* theCheckedImage, int theId, CheckboxListener* theCheckboxListener);
    };
}
