#include "Utils.h"

#include "DDInterface.h"
#include "SexyMatrix.h"

using namespace Sexy;

void Utils::SetFontLayerColor(ImageFont *font, std::string layerName, Color color)
{
    // TODO: Implement
}

void Utils::SetFontLayerColor(ImageFont *font, Color color)
{
    // TODO: Implement
}

void Utils::PushScale(Graphics* g, float theScaleX, float theScaleY, float theOrigX, float theOrigY)
{
    if (gIs3D)
    {
        SexyTransform2D aTransform;
        aTransform.Translate(-(g->mTransX + theOrigX), -(g->mTransY + theOrigY));
        aTransform.Scale(theScaleX, theScaleY);
        aTransform.Translate(g->mTransX + theOrigX, g->mTransY + theOrigY);
        g->Get3D()->PushTransform(aTransform /*, bool: constant-folded */);
    }
    else
    {
        g->PushState();
        g->SetScale(theScaleX, theScaleY, theOrigX, theOrigY);
    }
}

// NOTE: inlined in Bejeweled Blitz
void Utils::PopScale(Graphics *g)
{
    if (gIs3D)
        g->Get3D()->PopTransform();
    else
        g->PopState();
}
