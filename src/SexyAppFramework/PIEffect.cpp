#include "PIEffect.h"

using namespace Sexy;

void PILayer::SetVisible(bool visible)
{
    // TODO: Implement
}

PIEffect::PIEffect()
{
    // TODO: Implement
}

PIEffect::PIEffect(const PIEffect &thePIEffect)
{
    // TODO: Implement
}

PIEffect::~PIEffect()
{
    // TODO: Implement
}

bool PIEffect::LoadEffect(const std::string &thePath)
{
    // TODO: Implement
    return false;
}

void PIEffect::ResetAnim()
{
    // TODO: Implement
}

PIEffect *PIEffect::Duplicate()
{
    return new PIEffect(*this);
}

PILayer* PIEffect::GetLayer(int theIndex)
{
    if (theIndex < (int)mDef->mLayerDefVector.size())
        return &mLayerVector[theIndex];

    return nullptr;
}

PILayer* PIEffect::GetLayer(const std::string& theName)
{
    for (int i = 0; i < (int)mDef->mLayerDefVector.size(); i++)
    {
        // An empty name matches the first layer
        if (theName.empty() || stricmp(mDef->mLayerDefVector[i].mName.c_str(), theName.c_str()) == 0)
            return &mLayerVector[i];
    }

    return nullptr;
}

bool PIEffect::IsActive()
{
    // TODO: Implement
    return false;
}

void PIEffect::Update()
{
    // TODO: Implement
}

void PIEffect::Draw(Graphics *g)
{
    // TODO: Implement
}
