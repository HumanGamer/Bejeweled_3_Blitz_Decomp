#pragma once

#include <Common.h>
#include <Widget.h>

#include "CurvedVal.h"

namespace Sexy
{
    class Tooltip
    {
    public:
        Point mRequestedPos;
        Point mOffsetPos;
        int mWidth;
        int mHeight;
        int mArrowDir;
        std::wstring mHeaderText;
        std::wstring mBodyText;
        int mTimer;
        float mAlphaPct;
        bool mAppearing;

    public:
        // TODO: Implement
    };

    class TooltipManager : public Widget
    {
    public:
        enum
        {
            TOOLTIP_ARROW_UP,
            TOOLTIP_ARROW_DOWN,
            TOOLTIP_ARROW_LEFT,
            TOOLTIP_ARROW_RIGHT,
        };

        Point mCurrentRequestedPos;
        int mCurrentTooltipIdx;
        std::vector<Tooltip> mTooltips;
        CurvedVal mAlpha;
        CurvedVal mArrowOffset;

    public:
        TooltipManager();

        void RequestTooltip(Widget* theCallingWidget, std::wstring theHeaderText, std::wstring theBodyText, Point thePos, int theWidth, int theArrowDir, int theTimer);

        void Update() override;
        void Draw(Graphics *g) override;
    };
}
