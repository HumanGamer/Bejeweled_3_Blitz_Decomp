#include "Effects.h"

#include "Piece.h"

using namespace Sexy;

EffectsManager::EffectsManager(Board *board)
{
    // TODO: Implement
    mMouseVisible = false;
    // TODO: Implement
}

void EffectsManager::AddEffect(Effect *theEffect)
{
    // TODO: Implement
}

DistortEffect *EffectsManager::AddHeatwave(float x, float y, float theScale)
{
    // TODO: Implement
    return new DistortEffect;
}

void EffectsManager::FreePieceEffect(int thePieceId)
{
    // TODO: Implement
}

void EffectsManager::Clear()
{
    // TODO: Implement
}

Effect::Effect(int theType)
{
    // TODO: Implement
}

Effect::~Effect()
{
    // TODO: Implement
}

void Effect::Update()
{
    // TODO: Implement
}

void Effect::Draw(Graphics *g)
{
    // TODO: Implement
}

ParticleEffect::ParticleEffect(PIEffect *thePIEffect) : Effect(15) // TODO: Figure out effect ids enum
{
    // TODO: Implement
}

ParticleEffect::~ParticleEffect()
{
    // TODO: Implement
}

void ParticleEffect::Update()
{
    // TODO: Implement
}

void ParticleEffect::Draw(Graphics *g)
{
    // TODO: Implement
}

CoinFlyEffect::CoinFlyEffect(int theCounter, Piece *thePiece) // TODO: theCounter was optimized out
    : Effect(TYPE_CUSTOMCLASS)
{
    // TODO: Implement
}

void CoinFlyEffect::Update()
{
    // TODO: Implement
}

void CoinFlyEffect::Draw(Graphics *g)
{
    // TODO: Implement
}

PopAnimEffect::PopAnimEffect(PopAnim *thePopAnim)
    : Effect(TYPE_POPANIM)
{
    // TODO: Implement
}

PopAnimEffect::~PopAnimEffect()
{
    // TODO: Implement
}

void PopAnimEffect::Play()
{
    // TODO: Implement
}

void PopAnimEffect::Play(std::string theComposition)
{
    // TODO: Implement
}

void PopAnimEffect::Update()
{
    // TODO: Implement
}

void PopAnimEffect::Draw(Graphics *g)
{
    // TODO: Implement
}
