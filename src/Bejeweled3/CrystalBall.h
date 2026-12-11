#pragma once

#include <Common.h>
#include <ButtonWidget.h>

#include "CurvedVal.h"
#include "SharedImage.h"

namespace Sexy
{
    class PIEffect;
    class ButtonListener;

    class CrystalBall : public ButtonWidget
    {
    public:
        SharedImageRef mImage;
        PIEffect* mGlowEffect;
        PIEffect* mRayEffect;
        CurvedVal mFullPct;
        CurvedVal mScale;
        DPoint mOffset;
        float mZ;
        CurvedVal mXBob;
        CurvedVal mYBob;
        float mTextAlpha;
        CurvedVal mLeftArrowPct;
        CurvedVal mRightArrowPct;
        float mMouseOverPct;
        float mDists[10];
        float mTexDists[10];
        float mAlphas[10];
        float mDistMults[31];
        float mSins[31];
        float mCoss[31];

    public:
        CrystalBall(const std::wstring& theLabel, int theId, ButtonListener* theListener);
        ~CrystalBall() override;

        void Resize(int theX, int theY, int theWidth, int theHeight) override;

        void Update() override;
        void Draw(Graphics *g) override;

        void MouseEnter() override;
    };
}
