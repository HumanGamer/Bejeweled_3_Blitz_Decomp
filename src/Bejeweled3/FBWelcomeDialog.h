#pragma once

#include <Common.h>
#include <Dialog.h>

#include "Bej3Dialog.h"

namespace Sexy
{
    class FBWelcomeDialog : public Bej3Dialog
    {
    public:
        CurvedVal mButtonFlash;

    public:
        FBWelcomeDialog();
        ~FBWelcomeDialog() override;

        int GetPreferredHeight(int theWidth) override;

        void AddedToManager(WidgetManager *theWidgetManager) override;
        void Resize(int theX, int theY, int theWidth, int theHeight) override;
        void ButtonDepress(int theId) override;
        void Draw(Graphics *g) override;
    };
}
