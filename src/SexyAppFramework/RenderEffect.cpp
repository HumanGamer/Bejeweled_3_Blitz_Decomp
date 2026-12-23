#include "RenderEffect.h"

using namespace Sexy;

RenderEffectAutoState::RenderEffectAutoState(Graphics *inGraphics, RenderEffect *effect, int num)
{
    // TODO: Implement
}

RenderEffectAutoState::~RenderEffectAutoState()
{
    // TODO: Implement
}

void RenderEffectAutoState::Reset(Graphics *g, RenderEffect *effect, int num)
{
    // TODO: Implement
}

void RenderEffectAutoState::NextPass()
{
    if (mEffect != nullptr && mCurrentPass < mPassCount)
        mEffect->EndPass(mRunHandle, mCurrentPass);

    mCurrentPass++;

    if (mEffect != nullptr && mCurrentPass < mPassCount)
        mEffect->BeginPass(&mRunHandle, mCurrentPass);
}

bool RenderEffectAutoState::IsDone()
{
    return mCurrentPass >= mPassCount;
}

bool RenderEffectAutoState::PassUsesVertexShader()
{
    // TODO: Implement
    return false;
}

bool RenderEffectAutoState::PassUsesPixelShader()
{
    // TODO: Implement
    return false;
}

RenderEffectAutoState::operator bool()
{
    // TODO: Implement
    return false;
}

bool RenderEffectAutoState::operator!()
{
    // TODO: Implement
    return false;
}

const RenderEffectAutoState &RenderEffectAutoState::operator++(int num)
{
    // TODO: Implement
    return *this;
}

const RenderEffectAutoState &RenderEffectAutoState::operator++()
{
    NextPass();
    return *this;
}
