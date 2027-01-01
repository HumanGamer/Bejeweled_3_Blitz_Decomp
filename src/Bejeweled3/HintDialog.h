#pragma once

#include <Common.h>
#include <Dialog.h>

#include "Bej3Dialog.h"
#include "CheckboxListener.h"

namespace Sexy
{
    class Checkbox;

    class HintDialog : public Bej3Dialog, public CheckboxListener
    {
    public:
        Checkbox* mNoHintsCheckbox;

    public:
        HintDialog(SexyString theHeader, SexyString theText);
        ~HintDialog() override;

        void Draw(Graphics *g) override;
        int GetPreferredHeight(int theWidth) override;
    };
}
