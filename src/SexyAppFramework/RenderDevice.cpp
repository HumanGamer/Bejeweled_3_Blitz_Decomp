#include "RenderDevice.h"

using namespace Sexy;

void RenderDevice::DrawRect(const Rect &theRect, const Color &theColor, int theDrawMode)
{
    // Top edge
    FillRect(Rect(theRect.mX, theRect.mY, theRect.mWidth + 1, 1), theColor, theDrawMode);

    // Bottom edge
    FillRect(Rect(theRect.mX, theRect.mY + theRect.mHeight, theRect.mWidth + 1, 1), theColor, theDrawMode);

    // Left edge
    FillRect(Rect(theRect.mX, theRect.mY + 1, 1, theRect.mHeight - 1), theColor, theDrawMode);

    // Right edge
    FillRect(Rect(theRect.mX + theRect.mWidth, theRect.mY + 1, 1, theRect.mHeight - 1), theColor, theDrawMode);
}
