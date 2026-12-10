#pragma once

#include <Common.h>
#include <ButtonWidget.h>

#include "SharedImage.h"

namespace Sexy
{
    class ButtonListener;

    class CrystalBall : public ButtonWidget
    {
    public:
        SharedImageRef mImage;
        // TODO: Implement

    public:
        CrystalBall(const std::wstring& theLabel, int theId, ButtonListener* theListener);
        ~CrystalBall() override;
    };
}
