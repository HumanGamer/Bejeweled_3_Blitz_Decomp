#include "Tooltip.h"

using namespace Sexy;

TooltipManager::TooltipManager()
{
    mMouseVisible = false;
    mClip = false;
    mAlpha.SetCurve("b+0,1,0.01,1,####         ~~###");
    mArrowOffset.SetConstant(-16.0);
}

void TooltipManager::RequestTooltip(Widget *theCallingWidget, std::wstring theHeaderText, std::wstring theBodyText, Point thePos, int theWidth, int theArrowDir, int theTimer)
{
    // TODO: Implement
}

void TooltipManager::Update()
{
    // TODO: Implement
}

void TooltipManager::Draw(Graphics *g)
{
    // TODO: Implement
}
