#pragma once

#include <Common.h>

#include "Bej3Dialog.h"
#include "BSpline.h"
#include "CheckboxListener.h"
#include "DescParser.h"

namespace Sexy
{
    class PopAnim;
    class HelpWindow;
    class HyperlinkWidget;

    class HelpWindow : public Widget
    {
    public:
        std::vector<PopAnim*> mPopAnims;
        std::vector<SexyString> mCaptions;
        IntVector mXOfs;
        FloatVector mTextWidthScale;
        SexyString mHeaderText;

    public:
        HelpWindow();
        ~HelpWindow() override;

        void Update() override;
        void Draw(Graphics *g) override;

        void SetVisible(bool isVisible) override;
    };

    class HelpDialog : public Bej3Dialog, CheckboxListener
    {
    public:
        Rect mWindowRect;
        Bej3DialogButton *mTabButton[4];
        HelpWindow* mHelpWindow[4];
        bool mShowCheckbox;
        HyperlinkWidget* mPrevLink;
        HyperlinkWidget* mNextLink;
        bool mHasDrawn;
        bool mFirstDraw;

    public:
        HelpDialog(bool showCheckbox);
        ~HelpDialog() override;

        void Update() override;
        void Draw(Graphics *g) override;

        void ButtonDepress(int theId) override;
        void CheckboxChecked(int theId, bool checked) override;
    };
}
