#pragma once

#include <Common.h>
#include <CurvedVal.h>
#include <Dialog.h>

#include "DialogButton.h"

namespace Sexy
{
    class Bej3DialogButton;

    class Bej3Dialog : public Dialog
    {
    public:
        int mFlushPriority;
        CurvedVal mScale;
        bool mIsKilling;
        bool mCanEscape;
        bool mAllowDrag;

    public:
        Bej3Dialog(Image* theComponentImage, Image* theButtonComponentImage, int theId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode);
        // TODO: Implement

        Bej3DialogButton* NewButton(int theId, int theWidth, ButtonListener* theListener, Image* theButtonImage);
    };

    class Bej3DialogButton : public DialogButton
    {
    public:
        float mAlpha;
        SexyString mTooltipHeader;
        SexyString mTooltip;

    public:
        Bej3DialogButton(Image* theComponentImage, int theId, ButtonListener* theListener, Image* theButtonImage = nullptr); // TODO: Figure out constant folded `theButtonImage` argument

        // TODO: Implement
    };
}
