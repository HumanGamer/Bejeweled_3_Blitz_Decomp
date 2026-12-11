#include "CrystalBall.h"

#include "Bej3App.h"
#include "CurvedVal.h"
#include "DDInterface.h"
#include "Font.h"
#include "Graphics.h"
#include "Image.h"
#include "MemoryImage.h"
#include "PIEffect.h"
#include "Resources.h"
#include "SexyMatrix.h"
#include "SexyVector.h"
#include "Utils.h"

using namespace Sexy;

CrystalBall::CrystalBall(const std::wstring &theLabel, int theId, ButtonListener *theListener)
    : ButtonWidget(theId, theListener)
{
	mScale.SetConstant(0.17f);
	mZ = 0;
	mClip = false;
	mLabel = theLabel;
	mTextAlpha = 1.0f;
	mMouseOverPct = 0;
	mDoFinger = !theLabel.empty();

	mGlowEffect = PIEFFECT_CRYSTALBALL->Duplicate();
	mGlowEffect->mEmitAfterTimeline = true;
	mRayEffect = PIEFFECT_CRYSTALRAYS->Duplicate();
	mRayEffect->mEmitAfterTimeline = true;

	if (gIs3D)
	{
		mXBob.SetCurve("b;-3,3,0.003333,1,####     $~###    }####");
		mXBob.SetMode(1);
		mXBob.mInitAppUpdateCount = Rand() % 100;

		mYBob.SetCurve("b;-3,3,0.005,1,####     $~###    }####");
		mYBob.SetMode(1);
		mYBob.mInitAppUpdateCount = Rand() % 100;
	}
}

CrystalBall::~CrystalBall()
{
	delete mGlowEffect;
	delete mRayEffect;
}

void CrystalBall::Resize(int theX, int theY, int theWidth, int theHeight)
{
	Widget::Resize(theX, theY, theWidth, theHeight);

	SexyTransform2D aTrans;
	aTrans.LoadIdentity();

	float aScale = mScale.GetOutVal();
	if (mZ > 0)
		aScale = 0.00195f / mZ * aScale;

	double aSize = aScale * 5.3f;
	aTrans.Scale(((float)mFullPct.GetOutVal() * 0.5 + 1.0) * aSize,
		((float)mFullPct.GetOutVal() * 0.2f + 1.0) * aSize);

	mGlowEffect->mDrawTransform = aTrans;
	mRayEffect->mDrawTransform = aTrans;
}

void CrystalBall::Update()
{
	Widget::Update();

	mGlowEffect->Update();
	mRayEffect->Update();

	if (mIsOver)
		mMouseOverPct = min(mMouseOverPct + 0.05f, 1.0);
	else
		mMouseOverPct = max(mMouseOverPct - 0.05f, 0.0);
}

void CrystalBall::Draw(Graphics* g)
{
	if ((mParent != nullptr) && (mWidth == 0))
		return;

	Graphics3D* g3D = g->Get3D();
	if (g3D != nullptr)
	{
		SexyTransform2D aTrans;
		aTrans.Translate((float)mOffset.mX, (float)mOffset.mY);
		g3D->PushTransform(aTrans);
	}

	g->PushState();
	g->TranslateF(mWidth * 0.5 + (1.0 - mFullPct.GetOutVal()) * (mXBob.GetOutVal() * gApp->mArtRes / 1200.0),
		mHeight * 0.5 + (1.0 - mFullPct.GetOutVal()) * (mYBob.GetOutVal() * gApp->mArtRes / 1200.0));

	float aScale = mScale.GetOutVal();
	if (mZ > 0)
		aScale = 0.00195f / mZ * aScale;

	double aSize = aScale * 5.3f;
	float aScaleX = ((float)mFullPct.GetOutVal() * 0.5 + 1.0) * aSize;
	float aScaleY = ((float)mFullPct.GetOutVal() * 0.2f + 1.0) * aSize;

	for (int i = 0; i < 3; i++)
	{
		int aGray = (int)max((float)(1.0 - mFullPct.GetOutVal()) * 255.0, 0.0);
		mRayEffect->mColor = Color(aGray, aGray, aGray);
		mGlowEffect->mColor = Color(aGray, aGray, aGray);
	}

	mRayEffect->mDrawTransform.LoadIdentity();
	mRayEffect->mDrawTransform.Scale((float)gApp->mArtRes * aScaleX / 1200.0, (float)gApp->mArtRes * aScaleY / 1200.0);
	mRayEffect->Draw(g);

	g->SetColor(Color::White);
	g->SetDrawMode(Graphics::DRAWMODE_NORMAL);

	Transform aTransform;
	aTransform.Scale(aScaleX, aScaleY);
	g->DrawImageTransformF(IMAGE_CRYSTALBALL_SHADOW, aTransform, 0, 0);

	int aCel = mUpdateCnt / 4 % 40;
	g->DrawImageTransformF(IMAGE_CRYSTALBALL, aTransform,
		Rect(aCel % IMAGE_CRYSTALBALL->mNumCols * IMAGE_CRYSTALBALL->GetCelWidth(),
			aCel / IMAGE_CRYSTALBALL->mNumCols * IMAGE_CRYSTALBALL->GetCelHeight(),
			IMAGE_CRYSTALBALL->GetCelWidth(), IMAGE_CRYSTALBALL->GetCelHeight()), 0, 0);

	if (mIsDown)
	{
		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->DrawImageTransformF(IMAGE_CRYSTALBALL_GLOW, aTransform, 0, 0);
		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
	}

	std::vector<SexyVertex2D> aTriangles; // constructed, never used

	for (int aDistIdx = 0; aDistIdx < 10; aDistIdx++)
	{
		mDists[aDistIdx] = aDistIdx / 7.5;
		mTexDists[aDistIdx] = powf(mDists[aDistIdx], 1.0f - (float)mFullPct.GetOutVal() + 1.0f);
		mDists[aDistIdx] *= aScale;
		mAlphas[aDistIdx] = ((float)mFullPct.GetOutVal() * 0.25 + 0.75) - (1.0 - (float)mFullPct.GetOutVal()) * (mTexDists[aDistIdx] * 0.5);
		mTexDists[aDistIdx] *= (float)mFullPct.GetOutVal() * 0.25 + 0.75;
		if (aDistIdx == 9)
			mAlphas[9] = 1.0 - (1.0 - (float)mFullPct.GetOutVal()) * 10.0;
	}

	for (int i = 0; i <= 30; i++)
	{
		float anAngle = (i + 0.5) / 30.0 * 3.14159f * 2;
		mSins[i] = sinf(anAngle);
		mCoss[i] = cosf(anAngle);
		mDistMults[i] = powf(fabsf(sinf(anAngle * 2)), 6.0f) * (float)mFullPct.GetOutVal() * 0.2f + 1.0f;
	}

	if ((DDImage*)mImage != nullptr)
	{
		SexyVertex2D aVertices[30][10];

		for (int aDistIdx = 0; aDistIdx < 10; aDistIdx++)
		{
			for (int aRadIdx = 0; aRadIdx < 30; aRadIdx++)
			{
				float aDist = mDists[aDistIdx] * mDistMults[aRadIdx];
				float aRadX = (S(1920) - S(1200)) * 0.5 * (float)mFullPct.GetOutVal() + S(1200) * 0.5;
				float aRadY = (float)S(1200) * 0.5f;
				float aTexStretchX = aRadX / aRadY / 1.6f;
				float aTexStretchY = 1.0f;
				float aTexDist = mDistMults[aRadIdx] * mTexDists[aDistIdx];

				if (mImage->mWidth > S(1920))
				{
					aTexStretchX = (float)S(1920) / mImage->mWidth * aTexStretchX;
					aTexStretchY = (float)S(1200) / mImage->mHeight;
				}

				float anAlpha = max(mAlphas[aDistIdx], 0.0f);

				aVertices[aRadIdx][aDistIdx] = SexyVertex2D(
					aRadX * mCoss[aRadIdx] * aDist + g->mTransX,
					aRadY * mSins[aRadIdx] * aDist + g->mTransY,
					aTexDist * (mCoss[aRadIdx] * 0.5f) * aTexStretchX + 0.5f,
					mSins[aRadIdx] * 0.5f * aTexDist * aTexStretchY + 0.5f,
					Color(255, 255, 255, (int)(anAlpha * 255)).ToInt());
			}
		}

		SexyVertex2D aTriStrip[62];
		for (int aDistIdx = 0; aDistIdx < 9; aDistIdx++)
		{
			for (int aRadIdx = 0; aRadIdx <= 30; aRadIdx++)
			{
				aTriStrip[aRadIdx * 2]     = aVertices[aRadIdx % 30][aDistIdx];
				aTriStrip[aRadIdx * 2 + 1] = aVertices[aRadIdx % 30][aDistIdx + 1];
			}

			if (g3D != nullptr)
			{
				g3D->SetTexture(0, mImage);
				g3D->DrawPrimitiveEx(452, Graphics3D::PT_TriangleStrip, aTriStrip, 60, Color::White,
					Graphics::DRAWMODE_NORMAL, 0, 0);
			}
		}
	}

	mGlowEffect->mDrawTransform.LoadIdentity();
	mGlowEffect->mDrawTransform.Scale((float)gApp->mArtRes * aScaleX / 1200.0, (float)gApp->mArtRes * aScaleY / 1200.0);
	mGlowEffect->Draw(g);

	if (g3D != nullptr)
	{
		g3D->PopTransform();
	}
	else if ((mFullPct.GetOutVal() != 0) && ((DDImage*)mImage != nullptr))
	{
		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, (int)(mFullPct.GetOutVal() * 255)));
		g->DrawImage(mImage, (int)(S(-160) - g->mTransX), (int)(-g->mTransY));
	}

	g->PopState();

	CurvedVal aScaleCurve;
	aScaleCurve.SetCurve("b+1,1.3,0,1,####         ~~###");
	aScale = aScaleCurve.GetOutVal(mMouseOverPct) * 4.0 * aScale;

	float aVisibility = (1.0 - (float)mFullPct.GetOutVal() * 2) * mTextAlpha;
	if (aVisibility < 1.0)
	{
		g->PushState();
		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, (int)((1.0 - aVisibility) * 255)));
		aTransform.Reset();

		if (mLeftArrowPct.GetOutVal() > 0)
		{
			aTransform.Scale(-aScale, aScale);
			g->DrawImageTransformF(IMAGE_MENU_ARROW, aTransform,
				(1.0 - mLeftArrowPct.GetOutVal()) * S(200) + mWidth / 2, mHeight / 2);
		}
		else if (mRightArrowPct.GetOutVal() > 0)
		{
			aTransform.Scale(aScale, aScale);
			g->DrawImageTransformF(IMAGE_MENU_ARROW, aTransform,
				mWidth / 2 - (1.0 - mRightArrowPct.GetOutVal()) * S(200), mHeight / 2);
		}

		g->PopState();
	}

	if ((mLabel.length() > 0) && (aVisibility > 0))
	{
		g->SetFont(FONT_PLAYBUTTONS);
		Utils::SetFontLayerColor((ImageFont*)FONT_PLAYBUTTONS, "GLOWOUTLINE", Color(255, 255, 255));
		Utils::SetFontLayerColor((ImageFont*)FONT_PLAYBUTTONS, "BOTTOMGLOW", Color(224, 64, 160));
		Utils::SetFontLayerColor((ImageFont*)FONT_PLAYBUTTONS, "MAIN", Color(128, 0, 64, 160));
		g->SetColor(Color(255, 255, 255, (int)(aVisibility * 255)));

		Utils::PushScale(g, aScale, aScale, (float)(mWidth / 2), (float)(mHeight / 2));
		if (gIs3D)
		{
			g->PushState();
			g->mClipRect.mX -= 100;
			g->mClipRect.mWidth += 200;
		}

		g->DrawString(mLabel, mWidth / 2 - FONT_PLAYBUTTONS->StringWidth(mLabel) / 2, mHeight / 2 + S(34));

		if (gIs3D)
			g->PopState();

		Utils::PopScale(g);
	}
}

void CrystalBall::MouseEnter()
{
	ButtonWidget::MouseEnter();
}
