#include "Effects.h"

#include "Bej3App.h"
#include "Graphics.h"
#include "Piece.h"
#include "Board.h"
#include "DDImage.h"
#include "FacebookWidget.h"
#include "GraphicsRecorder.h"
#include "WidgetManager.h"
#include "MemoryImage.h"
#include "PIEffect.h"
#include "RenderEffect.h"
#include "Resources.h"
#include "Utils.h"

using namespace Sexy;

EffectsManager::EffectsManager(Board *theBoard)
{
    mAlpha = 1.0f;
    mBoard = theBoard;
    mApplyBoardTransformToDraw = false;
    mDisableMask = false;
    mIs3d = false;
    mX = 0;
    mY = 0;
    mClip = false;
    mMouseVisible = false;
    mHeightImage = nullptr;
    mHeightImageUsed = false;
    mHeightImageDirty = false;
    mHasAlpha = true;
    mRewindEffect = false;
}

EffectsManager::~EffectsManager()
{
    Clear();

    if (mHeightImage != nullptr)
    {
        mHeightImageSharedRT.Unlock();
        mHeightImage = nullptr;
    }
}

void EffectsManager::Clear()
{
    for (std::multimap<int, Effect*>::iterator anItr = mEffectMap.begin(); anItr != mEffectMap.end(); ++anItr)
        FreeEffect(anItr->second);

    mEffectMap.clear();
}

void EffectsManager::AddEffect(Effect *theEffect)
{
    mEffectMap.insert(std::pair<int, Effect*>(theEffect->mType, theEffect));
    theEffect->mFXManager = this;
}

void EffectsManager::FreePieceEffect(int thePieceId)
{
    std::multimap<int, Effect*>::iterator anItr = mEffectMap.begin();
    while (anItr != mEffectMap.end())
    {
        Effect* anEffect = anItr->second;
        if (anEffect->mPieceIdRel == thePieceId)
        {
            FreeEffect(anEffect);
            anItr = mEffectMap.erase(anItr);
        }
        else
            ++anItr;
    }
}

void EffectsManager::AddedToManager(WidgetManager *theWidgetManager)
{
    Widget::AddedToManager(theWidgetManager);
}

void EffectsManager::Update()
{
    Widget::Update();

	if (mBoard->mBoardHidePct == 1.0f)
		return;

	mIs3d = gApp->Is3DAccelerated();
	mWidth = gApp->mWidth;
	mHeight = gApp->mHeight;

	if (!mDistortEffectList.empty())
	{
		std::list<DistortEffect>::iterator aDistortItr = mDistortEffectList.begin();
		while (aDistortItr != mDistortEffectList.end())
		{
			bool isDone = !aDistortItr->mTexturePos.IncInVal();
			isDone &= !aDistortItr->mRadius.IncInVal();
			isDone &= !aDistortItr->mIntensity.IncInVal();
			isDone &= !aDistortItr->mMovePct.IncInVal();

			if (isDone)
				aDistortItr = mDistortEffectList.erase(aDistortItr);
			else
				++aDistortItr;
		}
	}

	std::multimap<int, Effect*>::iterator anItr = mEffectMap.begin();
	while (anItr != mEffectMap.end())
	{
		Effect* anEffect = anItr->second;

		anEffect->Update();
		if (anEffect->mDoubleSpeed)
			anEffect->Update();

		int aDiv = anEffect->mUpdateDiv != 0 ? anEffect->mUpdateDiv : 1;
		anEffect->mX += anEffect->mDX / (float)aDiv;
		anEffect->mY += anEffect->mDY / (float)aDiv;
		anEffect->mZ += anEffect->mDZ / (float)aDiv;

		if (mUpdateCnt % aDiv == 0)
		{
			anEffect->mDX *= anEffect->mDXScalar;
			anEffect->mDY = (anEffect->mDY + anEffect->mGravity) * anEffect->mDYScalar;
			anEffect->mDZ *= anEffect->mDZScalar;

			if ((anEffect->mFlags & 4) != 0 && anEffect->mDelay > 0.0f)
			{
				anEffect->mDelay = max(anEffect->mDelay - 0.01f, 0.0f);
			}
			else
			{
				anEffect->mAlpha += anEffect->mDAlpha;
				anEffect->mScale += anEffect->mDScale;
			}
		}

		switch (anEffect->mType)
		{
		case 0:
			if (anEffect->mUpdateDiv == 0 || mUpdateCnt % anEffect->mUpdateDiv == 0)
			{
				if (anEffect->mIsCyclingColor)
				{
					anEffect->mCurHue = (anEffect->mCurHue + 8) % 256;
					anEffect->mColor = Color(gApp->HSLToRGB(anEffect->mCurHue, 255, 128));
				}
				anEffect->mAngle += anEffect->mDAngle;
			}
			break;

		case Effect::TYPE_BLAST_RING:
			anEffect->mScale += 0.8f;
			anEffect->mAlpha -= 0.02f;
			break;

		case Effect::TYPE_EMBER:
		case Effect::TYPE_EMBER_FADEINOUT:
			anEffect->mScale += anEffect->mDScale;
			anEffect->mAngle += anEffect->mDAngle;
			if (anEffect->mType == Effect::TYPE_EMBER_FADEINOUT)
			{
				anEffect->mAlpha += anEffect->mDAlpha;
				if (anEffect->mAlpha >= 1.0f)
					anEffect->mDeleteMe = true;
				anEffect->mFrame = (int)(anEffect->mAlpha * 12.0f);
			}
			else if (anEffect->mColor.mRed + anEffect->mColor.mGreen == 0)
			{
				anEffect->mScale += 0.02f;
				anEffect->mAlpha -= 0.01f;
				if (anEffect->mAlpha <= 0.0f)
					anEffect->mDeleteMe = true;
			}
			break;

		case Effect::TYPE_FRUIT_SPARK:
			anEffect->mDY += anEffect->mGravity;
			anEffect->mAngle += gApp->Is3DAccelerated() ? anEffect->mDY * 0.02f : 0.0f;
			anEffect->mScale = min(anEffect->mScale + 0.05f, 0.5f);
			break;

		case Effect::TYPE_GEM_SHARD:
			if (mUpdateCnt % 2 == 0)
				anEffect->mFrame = (anEffect->mFrame + 1) % 40;
			anEffect->mDX *= anEffect->mDecel;
			anEffect->mDY *= anEffect->mDecel;
			anEffect->mAngle += anEffect->mDAngle;
			anEffect->mValue[0] += anEffect->mValue[2];
			anEffect->mValue[1] += anEffect->mValue[3];
			break;

		case Effect::TYPE_SPARKLE_SHARD:
			anEffect->mDX *= 0.98f;
			anEffect->mDY *= 0.98f;
			if (mUpdateCnt % anEffect->mUpdateDiv == 0)
				anEffect->mFrame = (anEffect->mFrame + 1) % 40;
			if (anEffect->mFrame == 14)
				anEffect->mDeleteMe = true;
			break;

		case Effect::TYPE_STEAM:
		{
			float aSpeed = sqrtf(anEffect->mDX * anEffect->mDX + anEffect->mDY * anEffect->mDY);
			anEffect->mDX *= anEffect->mValue[2];
			if (aSpeed <= anEffect->mValue[0])
				anEffect->mDAlpha = anEffect->mValue[1];
			else
				anEffect->mDY *= anEffect->mValue[2];
			anEffect->mAngle += anEffect->mDAngle;
			anEffect->mScale += anEffect->mDScale;
			break;
		}

		case Effect::TYPE_GLITTER_SPARK:
			anEffect->mAlpha = (Rand() % 5 != 0) ? 0.25f : 1.0f;
			break;

		case Effect::TYPE_WALL_ROCK:
			anEffect->mDX *= anEffect->mDecel;
			if (anEffect->mY > S(1300))
				anEffect->mDeleteMe = true;
			break;

		case Effect::TYPE_QUAKE_DUST:
			if (anEffect->mAlpha >= 1.0f)
			{
				anEffect->mAlpha = 1.0f;
				anEffect->mDAlpha = -0.01f;
			}
			break;

		case Effect::TYPE_HYPERCUBE_ENERGIZE:
			anEffect->mAngle += anEffect->mDAngle;
			break;
		}

		if (anEffect->mScale < anEffect->mMinScale)
		{
			anEffect->mDeleteMe = true;
			anEffect->mScale = anEffect->mMinScale;
		}
		else if (anEffect->mScale > anEffect->mMaxScale)
		{
			anEffect->mScale = anEffect->mMaxScale;
			if ((anEffect->mFlags & 1) != 0)
				anEffect->mDScale = -anEffect->mDScale;
		}

		if (anEffect->mAlpha > anEffect->mMaxAlpha)
		{
			anEffect->mAlpha = anEffect->mMaxAlpha;
			if ((anEffect->mFlags & 2) != 0)
				anEffect->mDAlpha = -anEffect->mDAlpha;
			else
				anEffect->mDeleteMe = true;
		}
		else if (anEffect->mAlpha <= 0.0f)
			anEffect->mDeleteMe = true;

		if (anEffect->mCurvedAlpha.HasBeenTriggered())
			anEffect->mDeleteMe = true;
		if (anEffect->mCurvedScale.HasBeenTriggered())
			anEffect->mDeleteMe = true;

		if (anEffect->mDeleteMe)
		{
			FreeEffect(anEffect);
			anItr = mEffectMap.erase(anItr);
		}
		else
			++anItr;
	}
}

void EffectsManager::DrawOverlay(Graphics *g)
{
	mHeightImageUsed |= !mDistortEffectList.empty();

	if (!mBoard->mIsWholeGameReplay &&
		(!mDistortEffectList.empty() || (mHeightImageDirty && mWidgetManager->mImage == g->mDestImage)))
	{
		RenderDistortEffects(g);
		if (mHeightImage != nullptr)
			ClearDistortionMap(g);
		mHeightImageDirty = false;
	}

	DoDraw(g, true);
}

void EffectsManager::DoDraw(Graphics *g, bool isOverlay)
{
    if (mBoard != nullptr && mBoard->mGameOverCount > 0 && mBoard->mSlideUIPct >= 1.0)
		return;

	Graphics3D* g3D = g->Get3D();
	if (mDisableMask && g3D != nullptr)
		g3D->SetMasking((Graphics3D::EMaskMode)0, 0, 0.25f, 0.5f);	// int argument is constant folded

	for (std::multimap<int, Effect*>::iterator anItr = mEffectMap.begin(); anItr != mEffectMap.end(); ++anItr)
	{
		Effect* anEffect = anItr->second;
		if (anEffect->mOverlay != isOverlay)
			continue;

		Piece* aPieceRel = nullptr;
		if (anEffect->mPieceIdRel != -1 && anEffect->mType != Effect::TYPE_PI && anEffect->mType != Effect::TYPE_POPANIM)
		{
			if (mBoard != nullptr)
				aPieceRel = mBoard->GetPieceById(anEffect->mPieceIdRel);
			if (aPieceRel == nullptr)
				continue;

			anEffect->mX += aPieceRel->mX + mBoard->mSlideUIPct * S(1260);
			anEffect->mY += aPieceRel->mY;
		}

		if (anEffect->mType == Effect::TYPE_CUSTOMCLASS)
		{
			anEffect->Draw(g);
			continue;
		}

		float aClampedAlpha = min(anEffect->mAlpha, 1.0f);
		float anAlpha = mAlpha * aClampedAlpha;

		// Writes the member on every effect, so it compounds. anAlpha uses the value from before this.
		if (mBoard != nullptr)
			mAlpha *= 1.0f - mBoard->mBoardHidePct;

		switch (anEffect->mType)
		{
		case 0:
		{
			g->SetColorizeImages(true);
			Color aColor = anEffect->mColor;
			aColor.mAlpha = (int)(anAlpha * 255.0f);
			g->SetColor(aColor);
			g->SetDrawMode(anEffect->mIsAdditive ? 1 : 0);
			if (anEffect->mImage != nullptr)
			{
				Utils::MyDrawImageRotated(g, anEffect->mImage, anEffect->mImage->GetCelRect(anEffect->mFrame),
					S(anEffect->mX), S(anEffect->mY), anEffect->mAngle, anEffect->mScale, anEffect->mScale);
				g->SetColorizeImages(false);
			}
			break;
		}

		case Effect::TYPE_GEM_SHARD:
		{
			anAlpha = mAlpha * anEffect->mAlpha;
			Color aColor = anEffect->mColor;
			if (anAlpha > 0.0f)
				anAlpha = sqrtf(anAlpha);
			aColor.mAlpha = (int)(anAlpha * 64.0f);
			g->SetColorizeImages(true);
			g->SetColor(aColor);

			Transform aTrans;
			aTrans.RotateRad(anEffect->mAngle);

			// Push the scale factors at least 0.25 away from zero (zero stays zero).
			float aScaleX = sin(anEffect->mValue[0]);
			if (aScaleX > 0.0f)
				aScaleX = max(aScaleX, 0.25f);
			else if (aScaleX < 0.0f)
				aScaleX = min(aScaleX, -0.25f);

			float aScaleY = sin(anEffect->mValue[1]);
			if (aScaleY > 0.0f)
				aScaleY = max(aScaleY, 0.25f);
			else if (aScaleY < 0.0f)
				aScaleY = min(aScaleY, -0.25f);

			aTrans.Scale(anEffect->mScale * aScaleX * 1.4f, anEffect->mScale * aScaleY * 1.4f);
			g->SetColorizeImages(true);
			g->SetDrawMode(0);
			aTrans.Scale(anEffect->mScale * 1.15f, anEffect->mScale * 1.15f);
			aColor.mAlpha = (int)(anAlpha * 255.0f);
			g->SetColor(aColor);

			// This may seem wrong, but yes, the multiplier really is the effect pointer in the original binary
			// Probably a mistake, but that's what it does.
			// TODO: We should look into this
			int aCel = (mUpdateCnt * (int)anEffect) % 8;
			float aX = S(anEffect->mX);
			float aY = S(anEffect->mY);
			Rect aSrcRect(IMAGE_SM_SHARDS->GetCelWidth() * aCel, 0,
				IMAGE_SM_SHARDS->GetCelWidth(), IMAGE_SM_SHARDS->GetCelHeight());
			gGR->DrawImageTransform(g, IMAGE_SM_SHARDS, aTrans, aSrcRect, (float)(int)aX, (float)(int)aY);

			float aFlash = fabs(sin(anEffect->mValue[0]) * sin(anEffect->mValue[1]));
			float aFade = min(max(2.0f - anEffect->mScale, 0.2f), 1.0f);
			g->SetColor(Color(0xFFFFFF, (int)(pow(aFlash, 5.0f) * (aFade * 255.0f) * anAlpha)));
			g->SetDrawMode(1);
			gGR->DrawImageTransform(g, IMAGE_SM_SHARDS_OUTLINE, aTrans, aSrcRect, (float)(int)aX, (float)(int)aY);

			g->SetColor(Color(0xFFFFFF, (int)(pow(aFlash, 7.5f) * 255.0f * anAlpha)));
			TRect<int> aDestRect(
				(int)((int)aX - (IMAGE_SPARKLE->GetCelWidth() / 2) * anEffect->mScale),
				(int)((int)aY - (IMAGE_SPARKLE->GetCelHeight() / 2) * anEffect->mScale),
				(int)(IMAGE_SPARKLE->GetCelWidth() * anEffect->mScale),
				(int)(IMAGE_SPARKLE->GetCelHeight() * anEffect->mScale));
			gGR->DrawImageCel(g, IMAGE_SPARKLE, aDestRect, aCel);
			g->SetDrawMode(0);
			g->SetColorizeImages(false);
			break;
		}

		case Effect::TYPE_SPARKLE_SHARD:
		{
			g->SetDrawMode(1);
			g->SetColorizeImages(true);
			anEffect->mColor.mAlpha = (int)(anAlpha * 255.0f);
			g->SetColor(anEffect->mColor);
			int aWidth = (int)(IMAGE_SPARKLE->GetCelWidth() * anEffect->mScale);
			int aHeight = (int)(IMAGE_SPARKLE->GetCelHeight() * anEffect->mScale);
			Rect aDestRect((int)S(anEffect->mX) - aWidth / 2, (int)S(anEffect->mY) - aHeight / 2, aWidth, aHeight);
			gGR->DrawImageCel(g, IMAGE_SPARKLE, aDestRect, anEffect->mFrame);
			g->SetColorizeImages(false);
			g->SetDrawMode(0);
			break;
		}

		case Effect::TYPE_STEAM:
		{
			g->SetDrawMode(anEffect->mIsAdditive ? 1 : 0);
			g->SetColorizeImages(true);
			Color aColor = anEffect->mColor;
			aColor.mAlpha = (int)(anAlpha * 255.0f);
			g->SetColor(aColor);
			Utils::MyDrawImageRotated(g, anEffect->mImage, anEffect->mImage->GetCelRect(anEffect->mFrame),
				S(anEffect->mX), S(anEffect->mY), anEffect->mAngle, anEffect->mScale, anEffect->mScale);
			break;
		}

		case Effect::TYPE_GLITTER_SPARK:
		{
			g->SetDrawMode(1);
			g->SetColorizeImages(true);
			g->SetColor(Color(255, 255, 128, (int)(anAlpha * 255.0f)));
			float aScale = anEffect->mScale * anAlpha;
			Utils::MyDrawImageRotated(g, IMAGE_GEM_FRUIT_SPARK, S(anEffect->mX), S(anEffect->mY),
				anEffect->mAngle, aScale, aScale);
			break;
		}

		case Effect::TYPE_FRUIT_SPARK:
		{
			g->SetDrawMode(1);
			g->SetColorizeImages(true);
			g->SetColor(Color(255, 255, 255, (int)(anAlpha * 255.0f)));
			float aScale = anEffect->mScale * anAlpha;
			Utils::MyDrawImageRotated(g, IMAGE_GEM_FRUIT_SPARK, S(anEffect->mX), S(anEffect->mY),
				anEffect->mAngle, aScale, aScale);
			break;
		}

		case Effect::TYPE_EMBER:
		case Effect::TYPE_EMBER_FADEINOUT:
		{
			g->SetColorizeImages(true);
			Color aColor = anEffect->mColor;
			g->SetDrawMode(1);
			aColor.mAlpha = (int)(anAlpha * 200.0f);
			g->SetColor(aColor);

			if (anEffect->mType == Effect::TYPE_EMBER_FADEINOUT)
			{
				int aCel = min((int)(anEffect->mAlpha * 64.0f), 63);
				Color aCelColor = anEffect->mColor;
				aCelColor.mAlpha = (int)(aCelColor.mAlpha * mAlpha);

				Transform aTrans;
				Rect aSrcRect(0, 0, 0, 0);
				if (g3D != nullptr)
				{
					aTrans.Scale(anEffect->mScale, anEffect->mScale);
					if (anEffect->mAngle != 0.0f)
						aTrans.RotateRad(anEffect->mAngle);
				}
				g->SetColor(aCelColor);
				aSrcRect = anEffect->mImage->GetCelRect(aCel);

				if (g3D != nullptr)
					gGR->DrawImageTransformF(g, anEffect->mImage, aTrans, aSrcRect, S(anEffect->mX), S(anEffect->mY));
				else
					gGR->DrawImageTransform(g, anEffect->mImage, aTrans, aSrcRect, S(anEffect->mX), S(anEffect->mY));
			}
			else
			{
				Utils::MyDrawImageRotated(g, anEffect->mImage, S(anEffect->mX), S(anEffect->mY),
					anEffect->mAngle, anEffect->mScale, anEffect->mScale);
			}
			break;
		}

		case Effect::TYPE_WALL_ROCK:
			g->SetColor(Color::White);
			g->SetDrawMode(0);
			g->DrawImageCel(anEffect->mImage, (int)S(anEffect->mX), (int)S(anEffect->mY), anEffect->mFrame);
			break;

		case Effect::TYPE_QUAKE_DUST:
			g->SetColor(Color::White);
			g->SetDrawMode(0);
			g->SetColorizeImages(true);
			g->mColor.mAlpha = (int)(anEffect->mAlpha * 255.0f);
			g->DrawImage(anEffect->mImage, (int)S(anEffect->mX), (int)S(anEffect->mY));
			break;

		case Effect::TYPE_HYPERCUBE_ENERGIZE:
		{
			g->SetDrawMode(1);
			g->SetColorizeImages(true);

			Transform aTrans;
			aTrans.Reset();
			int aGray = (int)(anEffect->mCurvedAlpha * mAlpha);
			g->SetColor(Color(aGray, aGray, aGray));
			float aSpin = pow((float)anEffect->mCurvedScale, 2.5f);

			aTrans.Scale(anEffect->mCurvedAlpha / 160.0f, anEffect->mCurvedAlpha / 320.0f);
			aTrans.RotateDeg(anEffect->mAngle * 0.1f * aSpin + 15.0f);
			gGR->DrawImageTransform(g, IMAGE_HYPERFLARELINE, aTrans, S(anEffect->mX), S(anEffect->mY));

			aTrans.Reset();
			aTrans.Scale(anEffect->mCurvedAlpha / 250.0f, anEffect->mCurvedAlpha / 500.0f);
			aTrans.RotateDeg(-anEffect->mAngle * 0.2f * aSpin - 45.0f);
			gGR->DrawImageTransform(g, IMAGE_HYPERFLARELINE, aTrans, S(anEffect->mX), S(anEffect->mY));

			aTrans.Reset();
			aTrans.Scale(anEffect->mCurvedAlpha / 300.0f, anEffect->mCurvedAlpha / 600.0f);
			aTrans.RotateDeg(anEffect->mAngle * 0.05f * aSpin + 60.0f);
			gGR->DrawImageTransform(g, IMAGE_HYPERFLARELINE, aTrans, S(anEffect->mX), S(anEffect->mY));

			aTrans.Reset();
			aTrans.Scale(anEffect->mCurvedScale * 0.6f, anEffect->mCurvedScale * 0.6f);
			gGR->DrawImageTransform(g, IMAGE_HYPERFLARERING, aTrans, S(anEffect->mX), S(anEffect->mY));
			break;
		}

		case Effect::TYPE_PI:
		case Effect::TYPE_POPANIM:
			anEffect->Draw(g);
			break;
		}

		if (aPieceRel != nullptr && anEffect->mType != Effect::TYPE_PI && anEffect->mType != Effect::TYPE_POPANIM)
		{
			anEffect->mX -= aPieceRel->mX;
			anEffect->mY -= aPieceRel->mY;
		}
	}
}

void EffectsManager::Draw(Graphics *g)
{
	DoDraw(g, false);

	if (mWidgetManager != nullptr)
		DeferOverlay(1);
}

void EffectsManager::BltDouble(Graphics *g, Image *theImage, const DRect &theDestRect, const Color &theColor, float theDestScale)
{
    BltDoubleFromSrcRect(g, theImage, theDestRect, theDestRect, theColor, theDestScale);
}

void EffectsManager::BltDoubleFromSrcRect(Graphics *g, Image *theImage, const DRect &theDestRect, const DRect &theSrcRect, const Color &theColor, float theDestScale)
{
    double anOfsX = -gApp->mScreenBounds.mX;
    double anOfsY = -gApp->mScreenBounds.mY;
    float aWidth = (float)gApp->mScreenBounds.mWidth;
    float aHeight = (float)gApp->mScreenBounds.mHeight;

    float u1 = (float)theSrcRect.mX / aWidth * theDestScale;
    float u2 = (float)(theSrcRect.mX + theSrcRect.mWidth) / aWidth * theDestScale;
    float v1 = (float)theSrcRect.mY / aHeight * theDestScale;
    float v2 = (float)(theSrcRect.mY + theSrcRect.mHeight) / aHeight * theDestScale;

    float aLeft = (float)(theDestRect.mX + anOfsX) - 0.5f;
    float aRight = (float)(theDestRect.mX + anOfsX + theDestRect.mWidth) - 0.5f;
    float aTop = (float)(theDestRect.mY + anOfsY) - 0.5f;
    float aBottom = (float)(theDestRect.mY + anOfsY + theDestRect.mHeight) - 0.5f;

    SexyVertex2DDT aVertices[4];

    // top left
    aVertices[0].x = aLeft;
    aVertices[0].y = aTop;
    aVertices[0].u = 0.0f;
    aVertices[0].v = 0.0f;
    aVertices[0].u2 = u1;
    aVertices[0].v2 = v1;

    // top right
    aVertices[1].x = aRight;
    aVertices[1].y = aTop;
    aVertices[1].u = 1.0f;
    aVertices[1].v = 0.0f;
    aVertices[1].u2 = u2;
    aVertices[1].v2 = v1;

    // bottom left
    aVertices[2].x = aLeft;
    aVertices[2].y = aBottom;
    aVertices[2].u = 0.0f;
    aVertices[2].v = 1.0f;
    aVertices[2].u2 = u1;
    aVertices[2].v2 = v2;

    // bottom right
    aVertices[3].x = aRight;
    aVertices[3].y = aBottom;
    aVertices[3].u = 1.0f;
    aVertices[3].v = 1.0f;
    aVertices[3].u2 = u2;
    aVertices[3].v2 = v2;

    g->Get3D()->SetTexture(0, theImage);
    g->Get3D()->DrawPrimitiveEx(SexyVF_XYZRHW | SexyVF_Diffuse | SexyVF_Specular | SexyVF_Tex2, Graphics3D::PT_TriangleStrip, aVertices, 2, theColor, 0, 0.0f, 0.0f);
}

void EffectsManager::RenderDistortEffects(Graphics *g)
{
    CreateDistortionMap();
	mHeightImageUsed = true;
	if (mHeightImage == nullptr)
		return;

	Graphics3D* g3D = g->Get3D();
	if (g3D == nullptr || !g3D->SupportsPixelShaders())
		return;

	Graphics aHeightG(mHeightImage);
	Graphics3D* aHeight3D = aHeightG.Get3D();
	aHeight3D->SetTextureLinearFilter(0, true);
	aHeight3D->SetTextureLinearFilter(1, true);
	aHeight3D->SetTextureWrap(0, true);
	aHeight3D->SetTextureWrap(1, true);
	g3D->SetTextureLinearFilter(0, true);
	g3D->SetTextureLinearFilter(1, true);

	float aParams[4];
	RenderEffect* aWaveEffect = aHeight3D->GetEffect(EFFECT_WAVE);
	for (RenderEffectAutoState aState(&aHeightG, aWaveEffect, 1); !aState.IsDone(); aState.NextPass())
	{
		for (std::list<DistortEffect>::iterator anItr = mDistortEffectList.begin(); anItr != mDistortEffectList.end(); ++anItr)
		{
			float anIntensity = anItr->mIntensity;
			float aPos = anItr->mTexturePos;

			// Four triangular weights centred at 0, 0.333, 0.667 and 1.
			aParams[0] = max(1.0f - fabs(aPos) * 3.0f, 0.0f) * anIntensity;
			aParams[1] = max(1.0f - fabs(aPos - 0.333f) * 3.0f, 0.0f) * anIntensity;
			aParams[2] = max(1.0f - fabs(aPos - 0.667f) * 3.0f, 0.0f) * anIntensity;
			aParams[3] = max(1.0f - fabs(aPos - 1.0f) * 3.0f, 0.0f) * anIntensity;

			float aRadius = anItr->mRadius;
			double aLeft = S((float)(anItr->mCenter.mX + anItr->mMoveDelta.mX * anItr->mMovePct - aRadius));
			double aTop = S((float)(anItr->mCenter.mY + anItr->mMoveDelta.mY * anItr->mMovePct - aRadius));
			TRect<double> aRect(aLeft * 0.5 + gApp->mScreenBounds.mX, aTop * 0.5 + gApp->mScreenBounds.mY,
				S(aRadius), S(aRadius));

			aWaveEffect->SetParameter("Params", aParams, 4);
			IMAGE_HEATWAVE->mImageFlags = (ImageFlags)8;
			BltDouble(&aHeightG, IMAGE_HEATWAVE, aRect, Color::White, 2.0f);
		}
	}

	RenderEffect* aDistortEffect = g3D->GetEffect(EFFECT_SCREEN_DISTORT);
	aParams[0] = 0.02f;
	aParams[1] = 0.02f;		// [2] and [3] keep whatever the loop left in them
	aDistortEffect->SetParameter("Params", aParams, 4);

	if (!mDistortEffectList.empty())
	{
		g3D->SetTexture(1, mHeightImage);

		SharedRenderTarget aScreenRT;
		Image* aScreenImage = aScreenRT.LockScreenImage("DistortFull");
		TRect<double> aRect(gApp->mScreenBounds.mX, gApp->mScreenBounds.mY,
			gApp->mScreenBounds.mWidth, gApp->mScreenBounds.mHeight);

		for (RenderEffectAutoState aState(g, aDistortEffect, 1); !aState.IsDone(); aState.NextPass())
			BltDouble(g, aScreenImage, aRect, Color(255, 255, 255, 64), 1.0f);

		g3D->SetTexture(1, nullptr);
		aScreenRT.Unlock();
	}
}

void EffectsManager::AddSteamExplosion(float theX, float theY, Color theColor)
{
    // TODO: This function was missing in the binary, it's probably \
    //         part of Board::ExplodeAtHelper that got inlined. \
    //         There's a good chance it's in Bejeweled Twist or Bejeweled 3 which \
    //         can be verified later.
}

DistortEffect *EffectsManager::AddHeatwave(float theX, float theY, float theScale)
{
	DistortEffect aDistortEffect;
	aDistortEffect.mCenter.mX = theX;
	aDistortEffect.mCenter.mY = theY;
	aDistortEffect.mRadius.mOutMax *= theScale;
	mDistortEffectList.push_back(aDistortEffect);
	return &mDistortEffectList.back();
}

void EffectsManager::CreateDistortionMap()
{
	if (mHeightImage != nullptr &&
		(mHeightImage->mWidth != gApp->mScreenBounds.mWidth / 2 || mHeightImage->mHeight != gApp->mScreenBounds.mHeight / 2))
	{
		mHeightImageSharedRT.Unlock();
		mHeightImage = nullptr;
	}

	if (mHeightImage == nullptr && gIs3D)
	{
		mHeightImage = mHeightImageSharedRT.Lock(gApp->mScreenBounds.mWidth / 2, gApp->mScreenBounds.mHeight / 2,
			8, "HeightImage");
		if (mHeightImage != nullptr)
			ClearDistortionMap(nullptr);
	}
}

void EffectsManager::ClearDistortionMap(Graphics *g)
{
	if (!gIs3D)
		return;

	mHeightImageUsed = false;
	Graphics aHeightG(mHeightImage);
	Graphics3D* g3D = aHeightG.Get3D();
	if (g3D != nullptr)
		g3D->ClearColorBuffer(Color(128, 128, 128, 255));
}

bool EffectsManager::IsEmpty()
{
    // TODO: This is inferred, it's possible that it also checked mDistortEffectList
    return mEffectMap.empty();
}

Effect *EffectsManager::AllocEffect(int theType)
{
	// TODO: This is inferred
    return new Effect(theType);
}

void EffectsManager::FreeEffect(Effect *theEffect)
{
	// TODO: This is inferred
    delete theEffect;
}

DDImage *EffectsManager::GetHeightImage()
{
    return mHeightImage;
}

Effect::Effect(int theType)
{
    mType = theType;
    mX = 0.0f;
    mY = 0.0f;
    mZ = 0.0f;
    mDX = 0.0f;
    mDY = 0.0f;
    mDZ = 0.0f;
    mDXScalar = 1.0f;
    mDYScalar = 1.0f;
    mDZScalar = 1.0f;
    mDoubleSpeed = false;
    mOverlay = false;
    mPieceIdRel = -1;
    mScale = 1.0f;
    mFrame = 0;
    mGravity = 0.0f;
    mDelay = 0.0f;
    mDScale = 0.0f;
    mMinScale = 0.0f;
    mMaxScale = 10000.0f;
    mDAngle = 0.0f;
    mAngle = 0.0f;
    mColor = Color(255, 255, 255);
    mAlpha = 1.0f;
    mDAlpha = -0.01f;
    mMaxAlpha = 1.0f;
    mIsCyclingColor = false;
    mCurHue = 0;
    mUpdateDiv = 1;
    mImage = nullptr;
    mFlags = 0;
    mIsAdditive = false;

    switch (mType)
    {
    case TYPE_STEAM:
        mImage = IMAGE_FX_STEAM;
        mGravity = S(-0.005f);
        mAngle = GetRandFloat() * 3.1415927f;
        mDAngle = GetRandFloat() * 0.04f;
        mAlpha = 0.85f;
        mDAlpha = 0.0f;
        mValue[0] = 0.5f;
        mValue[1] = -0.02f;
        mValue[2] = 0.95f;
        break;

    case TYPE_SPARKLE_SHARD:
        mUpdateDiv = Rand() % 4 + 3;
        mDX = S((Rand() % 20) * 0.1f - 1.0f);
        mDY = S((Rand() % 50) * 0.1f);
        mColor = Color(255, 255, 255);
        break;

    case TYPE_GEM_SHARD:
        mAlpha = 1.0f;
        mUpdateDiv = 0;
        mFrame = Rand() % 40;
        mDAlpha = -0.005f - fabs(GetRandFloat()) * 0.01f;
        mDecel = 1.0f;
        break;

    case TYPE_GLITTER_SPARK:
        mImage = IMAGE_GEM_FRUIT_SPARK;
        mIsAdditive = true;
        mGravity = S(0.01f);
        mAlpha = 1.0f;
        mDAlpha = 0.0f;
        mScale = 0.5f;
        mDScale = -0.005f;
        break;

    case TYPE_FRUIT_SPARK:
        mGravity = S(0.005f);
        mDX = GetRandFloat() * S(1.0f);
        mDY = GetRandFloat() * S(1.0f);
        mScale = 0.2f;
        mAlpha = 1.0f;
        mDAlpha = -0.005f;
        if (gApp->Is3DAccelerated())
            mAngle = GetRandFloat() * 3.1415927f;
        else
            mAngle = 0.0f;
        break;

    case TYPE_EMBER:
    case TYPE_EMBER_FADEINOUT:
        mImage = IMAGE_FIREPARTICLE;
        mColor = Color(255, Rand() % 64 + 64, Rand() % 32 + 30);
        mGravity = -0.0f;
        mScale = 0.75f;
        mDScale = 0.005f;
        mAngle = GetRandFloat() * 3.1415927f;
        mDAngle = 0.01f;
        if (mType == TYPE_EMBER_FADEINOUT)
        {
            mAlpha = 0.01f;
            mStage = 0;
            mDAlpha = 0.02f;
        }
        break;
    }

    mDeleteImage = false;
    mDeleteMe = false;
}

Effect::~Effect()
{
	if (mDeleteImage)
		delete mImage;
}

void Effect::Update()
{
	mCurvedAlpha.IncInVal();
	mCurvedScale.IncInVal();
}

void Effect::Draw(Graphics *g) {}

ParticleEffect::ParticleEffect(PIEffect *thePIEffect) : Effect(TYPE_PI) // TODO: Figure out effect ids enum
{
	mPIEffect = thePIEffect->Duplicate();
	mDAlpha = 0.0f;
	mDoDrawTransform = false;
}

ParticleEffect::~ParticleEffect()
{
	if (mPIEffect != nullptr)
		delete mPIEffect;
}

void ParticleEffect::Update()
{
	mCurvedAlpha.IncInVal();
	mCurvedScale.IncInVal();

	Transform aTrans;
	aTrans.Reset();
	aTrans.Scale(mScale, mScale);
	aTrans.RotateRad(mAngle);

	if (mPieceIdRel != -1)
	{
		Piece* aPiece = nullptr;
		if (mFXManager->mBoard != nullptr)
			aPiece = mFXManager->mBoard->GetPieceById(mPieceIdRel);

		if (aPiece != nullptr)
		{
			mX = aPiece->mX + 64.0f;
			mY = aPiece->mY + 64.0f;

			if (mFXManager->mBoard != nullptr)
				mX += mFXManager->mBoard->mSlideUIPct * 1260.0;
		}
		else
		{
			Stop();
			mPieceIdRel = -1;
		}
	}

	aTrans.Translate(mX, mY);
	aTrans.Scale(S(1.0f), S(1.0f));

	if (mDoDrawTransform)
		mPIEffect->mDrawTransform = aTrans.GetMatrix();
	else
		mPIEffect->mEmitterTransform = aTrans.GetMatrix();

	mPIEffect->Update();

	if (!mPIEffect->IsActive())
		mDeleteMe = true;
}

void ParticleEffect::Draw(Graphics *g)
{
	mPIEffect->mColor = Color(255, 255, 255, (int)(mFXManager->mAlpha * 255.0));
	mPIEffect->Draw(g);
}

void ParticleEffect::SetEmitAfterTimeline(bool theEmitAfterTimeline)
{
	mPIEffect->mEmitAfterTimeline = theEmitAfterTimeline;
}

void ParticleEffect::Stop()
{
	SetEmitAfterTimeline(false);
	mPIEffect->mFrameNum = (float)(mPIEffect->mLastFrameNum - 1);
}

CoinFlyEffect::CoinFlyEffect(int theCounter, Piece *thePiece) // TODO: theCounter was optimized out
    : Effect(TYPE_CUSTOMCLASS)
{
	mDAlpha = 0.0f;

	mTransPct.SetCurve("b+0,1,0.01,1,#### 0####    C~###    P~###");
	mCurvedScale.SetCurve("b+0,1,0.01,1,P### ~~###      QPoi: O:###", &mTransPct);
	mSinkPct.SetCurve("b+1,-1,0.01,1,P### %m###  kP###~?###     4####", &mTransPct);
	mCurvedAlpha.SetCurve("b+0,1,0.01,1,~###        Q~### O####", &mTransPct);

	if (thePiece != nullptr)
	{
		mX = mOrigX = thePiece->mX + 64.0f;
		mY = mOrigY = thePiece->mY + 64.0f;
		mRotPct = thePiece->mRotPct;
	}
	else
	{
		mX = mOrigX = 240.0f;
		mY = mOrigY = 260.0f;
		mRotPct = 0.0f;
		mSinkPct.SetCurve("b+1,-1,0.01,1,P###         ~####", &mTransPct);
	}
}

CoinFlyEffect::~CoinFlyEffect() = default;

void CoinFlyEffect::Update()
{
	mCurvedAlpha.IncInVal();
	mCurvedScale.IncInVal();

	mX = mOrigX - (mOrigX - 240.0) * mTransPct;
	mY = mOrigY - (mOrigY - 570.0) * mTransPct;

	mRotPct += 0.04f;
	if (mRotPct >= 1.0f)
		mRotPct -= 1.0f;

	mTransPct.IncInVal();
	mSinkPct.IncInVal();

	if (mTransPct.HasBeenTriggered())
	{
		mDeleteMe = true;
		mFXManager->mBoard->DepositCoin();
	}

	if (gApp->mFacebookWidget->mLoggedIn)
		gApp->mCoinImage = IMAGE_COIN_GOLD;
	else
		gApp->mCoinImage = IMAGE_COIN_SILVER;
}

void CoinFlyEffect::Draw(Graphics *g)
{
	Transform aTrans;
	aTrans.Scale(mCurvedScale, mCurvedScale);

	mSinkPct.GetOutVal();

	int aFrame = (int)(mRotPct * 20.0);

	g->PushState();
	g->SetColorizeImages(true);

	int aGlow = (int)(mCurvedAlpha * 96.0);
	g->SetDrawMode(1);
	g->SetColor(Color(aGlow, aGlow, aGlow));
	g->SetDrawMode(0);

	g->SetColor(Color::White);
	g->mColor.mAlpha = (int)(mCurvedAlpha * 255.0);
	g->SetDrawMode(0);

	float aY = S(mY);
	int aSinkDist = S(150);
	double aSinkPct = mSinkPct;
	float aX = S(mX);

	Image* aCoinImage = gApp->mCoinImage;
	Rect aSrcRect(
		(aFrame % aCoinImage->mNumCols) * aCoinImage->GetCelWidth(),
		(aFrame / aCoinImage->mNumCols) * aCoinImage->GetCelHeight(),
		aCoinImage->GetCelWidth(),
		aCoinImage->GetCelHeight());

	g->DrawImageTransform(aCoinImage, aTrans, aSrcRect, aX, aY + aSinkPct * aSinkDist);
	g->PopState();
}

PopAnimEffect::PopAnimEffect(PopAnim *thePopAnim)
    : Effect(TYPE_POPANIM)
{
	mPopAnim = thePopAnim->Duplicate();
	mDAlpha = 0.0f;
	mDoubleSpeed = true;
}

PopAnimEffect::~PopAnimEffect()
{
	delete mPopAnim;
}

void PopAnimEffect::Play()
{
	mPopAnim->Play(0);
}

void PopAnimEffect::Play(std::string theComposition)
{
	mPopAnim->Play(theComposition);
}

void PopAnimEffect::Stop()
{
	// TODO: This function is missing in the original binary
}

void PopAnimEffect::Update()
{
	mCurvedAlpha.IncInVal();
	mCurvedScale.IncInVal();

	int aScale = (int)mScale;
	int aWidth = S(mPopAnim->mAnimRect.mWidth) * aScale;
	int aHeight = S(mPopAnim->mAnimRect.mHeight) * aScale;

	Transform aTrans;
	aTrans.Reset();
	aTrans.Scale((float)aScale, (float)aScale);
	aTrans.Translate((float)(-aWidth / 2), (float)(-aHeight / 2));
	aTrans.RotateRad(mAngle);
	aTrans.Translate((float)(aWidth / 2), (float)(aHeight / 2));

	if (mPieceIdRel != -1)
	{
		Piece* aPiece = nullptr;
		if (mFXManager->mBoard != nullptr)
			aPiece = mFXManager->mBoard->GetPieceById(mPieceIdRel);

		if (aPiece != nullptr)
		{
			mX = aPiece->mX + 64.0f;
			mY = aPiece->mY + 64.0f;

			if (mFXManager->mBoard != nullptr)
				mX += mFXManager->mBoard->mSlideUIPct * 1260.0;
		}
		else
			mPieceIdRel = -1;
	}

	aTrans.Translate(S(mX) - aWidth / 2, S(mY) - aHeight / 2);
	mPopAnim->mTransform = aTrans.GetMatrix();

	mPopAnim->Update();
	if (mDoubleSpeed)
		mPopAnim->Update();

	if (!mPopAnim->IsActive())
		mDeleteMe = true;
}

void PopAnimEffect::Draw(Graphics *g)
{
	mPopAnim->mColor = Color(255, 255, 255, (int)(mFXManager->mAlpha * 255.0));
	mPopAnim->Draw(g);
}

DistortEffect::DistortEffect() : mCenter(0.0, 0.0), mMoveDelta(0.0, 0.0)
{
    mType = TYPE_RING;
    mTexturePos.SetCurve("b+0,1,0.013333,1,#.<_         ~~Vf2");
    mRadius.SetCurve("b+0,175,0.013333,1,#59{         ~~###");
    mIntensity.SetCurve("b+0,1,0.013333,1,####  >~###       c####");
    mMovePct.SetConstant(0.0);
}
