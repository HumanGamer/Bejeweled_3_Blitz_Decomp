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
        // TODO: Implement

        bool IsChecked();
    };
}
