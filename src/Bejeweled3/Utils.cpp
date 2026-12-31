#include "Utils.h"

#include "DDInterface.h"
#include "GraphicsRecorder.h"
#include "Image.h"
#include "SexyMatrix.h"

using namespace Sexy;

float Sexy::GetRandFloat()
{
    return (float)((double)(Rand() % 1000000 - 500000) / 500000.0);
}

void Utils::SetFontLayerColor(ImageFont *theFont, std::string theName, Color theColor)
{
    std::string aModName = theName + "__MOD";

    for (auto anItr = theFont->mActiveLayerList.begin(); anItr != theFont->mActiveLayerList.end(); ++anItr)
    {
        if (_stricmp(anItr->mBaseFontLayer->mLayerName.c_str(), theName.c_str()) == 0 ||
            _stricmp(anItr->mBaseFontLayer->mLayerName.c_str(), aModName.c_str()) == 0)
        {
            anItr->mBaseFontLayer->mColorMult = theColor;
        }
    }
}

void Utils::SetFontLayerColor(Sexy::ImageFont* theFont, int theLayer, Sexy::Color theColor)
{
    int aLayerIndex = 0;

    for (auto anItr = theFont->mFontData->mFontLayerList.begin();
         anItr != theFont->mFontData->mFontLayerList.end();
         ++anItr)
    {
        if (anItr->mLayerName.length() < 6 ||
            anItr->mLayerName.substr(anItr->mLayerName.length() - 5) != "__MOD")
        {
            if (aLayerIndex == theLayer)
            {
                anItr->mColorMult = theColor;

                auto aNextItr = anItr;
                ++aNextItr;
                if (aNextItr != theFont->mFontData->mFontLayerList.end())
                {
                    if (aNextItr->mLayerName == anItr->mLayerName + "__MOD")
                        aNextItr->mColorMult = theColor;
                }
                return;
            }
            ++aLayerIndex;
        }
    }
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

Color Utils::ColorLerp(Color theColor1, Color theColor2, float theT)
{
    Color aColor = theColor1;
    aColor.mRed   += (theColor2.mRed   - theColor1.mRed)   * theT;
    aColor.mGreen += (theColor2.mGreen - theColor1.mGreen) * theT;
    aColor.mBlue  += (theColor2.mBlue  - theColor1.mBlue)  * theT;
    aColor.mAlpha += (theColor2.mAlpha - theColor1.mAlpha) * theT;
    return aColor;
}

// TODO: Figure out folded `theJust` argument
void Utils::DrawImageCentered(Graphics *g, Image *theImage, float theX, float theY, int theJust, float theScaleX, float theScaleY)
{
    if (theScaleX != 1.0f && theScaleY != 1.0f)
    {
        Transform aTrans;
        aTrans.Scale(theScaleX, theScaleY);
        aTrans.Translate(theX, theY);
        gGR->DrawImageTransformF(g, theImage, aTrans, 0.0f, 0.0f);
    }
    else
    {
        float aWidth = theImage->mWidth * theScaleX;
        float aHeight = theImage->mHeight * theScaleY;
        theX -= aWidth * 0.5f;
        theY -= aHeight * 0.5f;

        if (theScaleX != 1.0f || theScaleY != 1.0f)
            gGR->DrawImage(g, theImage, (int)theX, (int)theY, (int)aWidth, (int)aHeight);
        else if ((theX != (int)theX || theY != (int)theY) && gIs3D)
            gGR->DrawImageF(g, theImage, theX, theY);
        else
            gGR->DrawImage(g, theImage, (int)theX, (int)theY);
    }
}

void Utils::MyDrawImageRotated(Graphics* g, Image* theImage, const Rect& theSrcRect, float theX, float theY, double theRot, float theScaleX, float theScaleY)
{
    Transform aTrans;

    if (theRot == 0.0)
    {
        int aWidth = (int)(theImage->GetCelWidth() * theScaleX);
        int aHeight = (int)(theImage->GetCelHeight() * theScaleY);
        TRect<int> aDestRect((int)(theX - aWidth / 2), (int)(theY - aHeight / 2), aWidth, aHeight);

        if (theScaleX == 1.0f && theScaleY == 1.0f)
            gGR->DrawImage(g, theImage, aDestRect.mX, aDestRect.mY, theSrcRect);
        else
            gGR->DrawImage(g, theImage, aDestRect, theSrcRect);
    }
    else
    {
        if (theScaleX != 1.0f || theScaleY != 1.0f)
            aTrans.Scale(theScaleX, theScaleY);
        aTrans.RotateRad((float)theRot);
        gGR->DrawImageTransform(g, theImage, aTrans, theSrcRect, theX, theY);
    }
}

void Utils::MyDrawImageRotated(Graphics* g, Image* theImage, float theX, float theY, double theRot, float theScaleX, float theScaleY)
{
    Rect aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
    MyDrawImageRotated(g, theImage, aSrcRect, theX, theY, theRot, theScaleX, theScaleY);
}
