#pragma once

#include <Common.h>

#include "Bej3Dialog.h"
#include "CheckboxListener.h"
#include "SliderListener.h"

namespace Sexy
{
    class OptionsDialog : public Bej3Dialog, SliderListener, CheckboxListener
    {
    public:
        // TODO: Implement

    public:
        OptionsDialog(bool buttons);
        ~OptionsDialog() override;

        void UpdateValues();

        // TODO: Implement
    };
}
