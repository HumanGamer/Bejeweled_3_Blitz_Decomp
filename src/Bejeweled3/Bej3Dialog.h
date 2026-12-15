#pragma once

#include <Common.h>
#include <CurvedVal.h>
#include <Dialog.h>

namespace Sexy
{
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
    };
}
