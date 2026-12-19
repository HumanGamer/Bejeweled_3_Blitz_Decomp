#pragma once

#include <Common.h>
#include <Dialog.h>

#include "Bej3Dialog.h"
#include "EditListener.h"

namespace Sexy
{
    class EditWidget;

    class NewUserDialog : public Bej3Dialog, EditListener
    {
    public:
        EditWidget* mNameWidget;
        SexyString mOrigString;
        bool mHasForcedUppercase;

    public:
        NewUserDialog(bool doButtons, bool isRename);
        ~NewUserDialog() override;

        int GetPreferredHeight(int theWidth) override;
        void Resize(int theX, int theY, int theWidth, int theHeight) override;
        void Draw(Graphics *g) override;

        SexyString GetName();
        bool AllowChar(int theId, SexyChar theChar) override;
        bool AllowText(int theId, const SexyString& theText) override;

        void EditWidgetText(int theId, const SexyString &theString) override;
    };
}
