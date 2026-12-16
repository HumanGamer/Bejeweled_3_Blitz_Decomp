#pragma once

#include <Common.h>
#include <Dialog.h>

#include "NewUserDialog.h"

namespace Sexy
{
    class WelcomeDialog : public NewUserDialog
    {
    public:
        CurvedVal mButtonFlash;

    public:
        WelcomeDialog();
        ~WelcomeDialog() override;

        void AddedToManager(WidgetManager *theWidgetManager) override;
        void Resize(int theX, int theY, int theWidth, int theHeight) override;
        void Draw(Graphics *g) override;
    };
}
