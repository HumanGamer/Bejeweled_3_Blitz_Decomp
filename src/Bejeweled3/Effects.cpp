#include "Effects.h"

using namespace Sexy;

EffectsManager::EffectsManager(Board *board)
{
    // TODO: Implement
}

void EffectsManager::AddEffect(Effect *theEffect)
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
