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
        // TODO: Implement
    };
}
