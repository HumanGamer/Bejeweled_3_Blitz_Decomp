#include "MainMenu.h"

#include "Background.h"
#include "Bej3App.h"
#include "CrystalBall.h"
#include "Image.h"
#include "ImageFont.h"
#include "Profile.h"
#include "Resources.h"
#include "SexyCache.h"
#include "WidgetManager.h"

namespace Sexy
{
    class Font;
    class Background;
}

using namespace Sexy;

MainMenu::MainMenu()
{
    mHighestVirtFPS = 0.0f;
    mBackground = nullptr;
    mClip = false;
    mHasAlpha = true;

    mRotation.SetConstant(0.0);

    mLeftButton = new CrystalBall(L"OPTIONS", 100, this);
    AddWidget(mLeftButton);

    mRightButton = new CrystalBall(L"RECORDS", 101, this);
    AddWidget(mRightButton);

    mPlayCrystalBall = new CrystalBall(L"PLAY", 2, this);
    mPlayCrystalBall->SetVisible(false);
    AddWidget(mPlayCrystalBall);

    mUserButton = nullptr;
    mUserNameFont = nullptr;
#ifndef BEJ_BLITZ_109_7400
    mBoostButton = nullptr;
#endif
    mFacebookButton = nullptr;
    mLogoutButton = nullptr;
    mHelpButton = nullptr;
    mQuitButton = nullptr;
    mRecordsScreen = nullptr;

    if (!SexyCache::Connected())
    {
        mBkgBlackAlpha.SetConstant(0.0);
        mForeBlackAlpha.SetCurve("b;0,1,0.00125,1,~### Q~###        O####", nullptr);
        mBWPct.SetConstant(1.0);
        mLogoAlpha.SetCurve("b;0,1,0.005,1,####         ~~###", nullptr);
        mLoaderAlpha.SetCurve("b;0,1,0.005,1,####         ~~###", nullptr);
        mTipTextAlpha.SetCurve("b;0,1,0.002,1,#### O####    R~###   }~###", nullptr);
        mGeomGlowAlpha.SetConstant(1.0);
        mCrystalAppearAlpha.SetConstant(0.0);
        mTitleAlpha.SetConstant(0.0);
        mOfflineUIAlpha.SetConstant(0.0);
        mButtonRotationAdd.SetConstant(0.3);
        mRotation.SetConstant(-1.0);

        mLeftButton->SetVisible(false);
        mRightButton->SetVisible(false);
    }
    else
    {
        mBkgBlackAlpha.SetConstant(1.0);
        mCrystalAppearAlpha.SetConstant(1.0);
        mTitleAlpha.SetConstant(1.0);
        mOfflineUIAlpha.SetConstant(1.0);
    }

    mLoaded = false;
    mSwitchedMusic = false;
    mDispLoadPct = 0.0f;
    mOptionsDialog = nullptr;
    mPlayBackground = nullptr;
    mFinishedLoadSequence = false;
    mWantsLoginScreen = false;
#ifdef BEJ_BLITZ_109_7400
    mBoostUIDialogLogin = false;
#endif
    mWantsCloseBrowser = false;
    mFirstRotate = true;
    mFirstLoginRotate = true;

    SetupBackground();

    if (SexyCache::Connected())
        Update();
}

MainMenu::~MainMenu()
{
    // TODO: Implement
}

void MainMenu::ResizeButtons()
{
    // TODO: Implement
}

void MainMenu::SetupBackground()
{
    if (gApp->Is3DAccelerated())
    {
        mBackground = new Background(_S("images\\1200\\backgrounds\\main_menu\\main_menu.pam"), false, true);
        mBackground->mExtraImgScale = 0.5;
    }
    else
    {
        mBackground = new Background(_S("images\\NonResize\\2donly\\mainmenu\\background"), false, true);
        mBackground->mClip = false;
        gApp->mWidgetManager->AddWidget(mBackground);
    }

    mBackground->mZOrder = -1;

    double val = mRotation.GetOutVal(1920 * gApp->mArtRes);
    mBackground->Resize((int)((-1120.0 - val * 960.0) * (double)gApp->mArtRes / 1200.0), 0, 1920 * gApp->mArtRes / 1200, 1200 * gApp->mArtRes / 1200);

    // TODO: Implement
}

void MainMenu::Update()
{
    // TODO: Implement
}

void MainMenu::Draw(Graphics* g)
{
	if (mUpdateCnt == 0)
		Update();

	DeferOverlay();

	float aNightAlpha = min(2.3f - mBkgBlackAlpha.GetOutVal() * mDispLoadPct * 2, 1.0);
	float aBlackPct = max(min(mBkgBlackAlpha.GetOutVal() * mDispLoadPct * 3.0, 1.0), 0.0);
	aNightAlpha -= aBlackPct * 0.4f;
	float aGeomAlpha = min(1.9 - mDispLoadPct * 2.1f, 1.0);

	if ((aGeomAlpha > 0) && (aNightAlpha > 0) && gApp->Is3DAccelerated())
	{
		float aBright = min(mDispLoadPct * 3.0, 1.0);
		g->PushState();
		g->SetColorizeImages(true);
		g->SetColor(Color((int)(aBright * 255), (int)(aBright * 255), (int)(aBright * 255), (int)(255 * aGeomAlpha)));
		g->DrawImage(IMAGE_MAIN_MENU_NIGHT, 0, 0, IMAGE_MAIN_MENU_NIGHT->mWidth * 2, IMAGE_MAIN_MENU_NIGHT->mHeight * 2);
		g->PopState();
	}

	Graphics3D* g3D = nullptr;//g->Get3D();
	if (g3D != nullptr)
	{
		/*g->PushState();
		g3D->ClearMask();
		g3D->SetBackfaceCulling(false, true);
		// Graphics3D::COMPARE_ALWAYS 8
		g3D->SetDepthState(Graphics3D::COMPARE_ALWAYS, false);
		g3D->Set3DTransformState(SexyCoords3(), mCamera);
		g3D->SetTextureLinearFilter(0, true);
		g3D->SetBlend(Graphics3D::BLEND_DEFAULT, Graphics3D::BLEND_DEFAULT);	// 0xFFFF, 0xFFFF
		if (aGeomAlpha < 1.0)
			g3D->Render3DObject(gApp->mTempleObject, SexyTransform3D(), Color::White, false);
		g->PopState();

		if (mLeftButton->mVisible)
		{
			g->PushState();
			g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);

			Transform aTrans;
			SexyVector3 aPos;
			float aX, aY;

			aPos = mButtonCamera.EyeToScreen(SexyVector3(-1.0f, 2.15f, 0.0f).Enter(mButtonCamera.mCoords));
			aX = gApp->mScreenBounds.mX + 160 * gApp->mArtRes / 1200 + aPos.x * gApp->mScreenBounds.mWidth;
			aY = aPos.y * gApp->mScreenBounds.mHeight;
			aTrans.RotateDeg(mUpdateCnt * 0.3f);
			aTrans.Scale(1.4f, 0.2f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);
			aTrans.Reset();
			aTrans.RotateDeg(mUpdateCnt * 0.1f);
			aTrans.Scale(-1.4f, 0.2f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);

			aPos = mButtonCamera.EyeToScreen(SexyVector3(0.6f, 2.15f, 0.0f).Enter(mButtonCamera.mCoords));
			aX = gApp->mScreenBounds.mX + 160 * gApp->mArtRes / 1200 + aPos.x * gApp->mScreenBounds.mWidth;
			aY = aPos.y * gApp->mScreenBounds.mHeight;
			aTrans.Reset();
			aTrans.RotateDeg(mUpdateCnt * 0.3f + 90.0f);
			aTrans.Scale(1.4f, 0.2f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);
			aTrans.Reset();
			aTrans.RotateDeg(mUpdateCnt * 0.1f + 90.0f);
			aTrans.Scale(-1.4f, 0.2f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);

			aPos = mButtonCamera.EyeToScreen(SexyVector3(-0.2f, 2.15f, 0.0f).Enter(mButtonCamera.mCoords));
			aX = gApp->mScreenBounds.mX + 160 * gApp->mArtRes / 1200 + aPos.x * gApp->mScreenBounds.mWidth;
			aY = aPos.y * gApp->mScreenBounds.mHeight;
			aTrans.Reset();
			aTrans.RotateDeg(mUpdateCnt * 0.3f + 180.0f);
			aTrans.Scale(2.0f, 0.3f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);
			aTrans.Reset();
			aTrans.RotateDeg(mUpdateCnt * 0.1f + 180.0f);
			aTrans.Scale(-2.0f, 0.3f);
			g->DrawImageTransform(IMAGE_CRYSTAL_SHADOW, aTrans, aX, aY);

			g->PopState();
		}*/
	}
	else
	{
		g->SetColorizeImages(true);
		int aVal = (int)(255 - max(aGeomAlpha * 160.0, 0.0));
		g->SetColor(Color(aVal, aVal, aVal, 255));
		g->DrawImage(IMAGE_2DONLY_MAINMENU_FOREGROUND, (int)(-600.0 - mRotation.GetOutVal() * 600.0),
			gImgOffsets[IMAGE_2DONLY_MAINMENU_FOREGROUND_ID] ? gImgOffsets[IMAGE_2DONLY_MAINMENU_FOREGROUND_ID]->mY : 0); // TODO: Inlined Sexy::ImgYOfs
	}

	if ((mTitleAlpha.GetOutVal() > 0) && mLoaded)
	{
		g->PushState();
		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, (int)(mTitleAlpha.GetOutVal() * 255)));
		int aOfsX = gImgOffsets[IMAGE_MAIN_MENU_BEJEWELED_ID] ? gImgOffsets[IMAGE_MAIN_MENU_BEJEWELED_ID]->mX : 0; // TODO: Inlined Sexy::ImgXOfs
		int aOfsY = gImgOffsets[IMAGE_MAIN_MENU_BEJEWELED_ID] ? gImgOffsets[IMAGE_MAIN_MENU_BEJEWELED_ID]->mY : 0; // TODO: Inlined Sexy::ImgYOfs
		g->DrawImage(IMAGE_MAIN_MENU_BEJEWELED, gApp->mArtRes * aOfsX / 1200, gApp->mArtRes * aOfsY / 1200);
		g->PopState();
	}

	/*if ((mOfflineUIAlpha.GetOutVal() > 0) && mLoaded)
	{
		g->PushState();
		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, (int)(mUnderLoginUIAlpha.GetOutVal() * (mOfflineUIAlpha.GetOutVal() * 255))));
		g->PushColorMult();
		int aOfsX = gImgOffsets[IMAGE_MAIN_MENU_MINI_BOOST_BAR_ID] ? gImgOffsets[IMAGE_MAIN_MENU_MINI_BOOST_BAR_ID]->mX : 0; // TODO: Inlined Sexy::ImgXOfs
		int aOfsY = gImgOffsets[IMAGE_MAIN_MENU_MINI_BOOST_BAR_ID] ? gImgOffsets[IMAGE_MAIN_MENU_MINI_BOOST_BAR_ID]->mY : 0; // TODO: Inlined Sexy::ImgYOfs
		g->DrawImage(IMAGE_MAIN_MENU_MINI_BOOST_BAR, gApp->mArtRes * aOfsX / 1200, gApp->mArtRes * aOfsY / 1200);
		gApp->DrawMoney(g, gApp->mProfile->mStats[19], 880 * gApp->mArtRes / 1200, 994 * gApp->mArtRes / 1200, true);
		g->PopColorMult();

		g->SetFont(FONT_DIALOG_HEADER);
		g->SetColor(Color(255, 255, 255, (int)(mUnderLoginUIAlpha.GetOutVal() * (mOfflineUIAlpha.GetOutVal() * 255))));
		Utils::SetFontLayerColor((ImageFont*)FONT_DIALOG_HEADER, "OUTLINE", Color(64, 0, 32));
		Utils::SetFontLayerColor((ImageFont*)FONT_DIALOG_HEADER, "GLOW", Color(224, 64, 160));
		g->WriteString(gApp->mProfile->mProfileName, 960 * gApp->mArtRes / 1200, 840 * gApp->mArtRes / 1200, -1, 0);

		g->SetFont(FONT_LINK);
		g->SetColor(mUserButton->mIsOver ? Color(255, 200, 255) : Color::White);
		g->mColor.mAlpha = (int)(mUnderLoginUIAlpha.GetOutVal() * (mOfflineUIAlpha.GetOutVal() * 255));
		g->WriteString(L"Click here to change user", 960 * gApp->mArtRes / 1200, 880 * gApp->mArtRes / 1200, -1, 0);

		g->SetColor(Color(255, 255, 255, g->mColor.mAlpha));
		aOfsX = gImgOffsets[IMAGE_MAIN_MENU_LOGIN_TEXT_ID] ? gImgOffsets[IMAGE_MAIN_MENU_LOGIN_TEXT_ID]->mX : 0; // TODO: Inlined Sexy::ImgXOfs
		aOfsY = gImgOffsets[IMAGE_MAIN_MENU_LOGIN_TEXT_ID] ? gImgOffsets[IMAGE_MAIN_MENU_LOGIN_TEXT_ID]->mY : 0; // TODO: Inlined Sexy::ImgYOfs
		g->DrawImage(IMAGE_MAIN_MENU_LOGIN_TEXT, gApp->mArtRes * aOfsX / 1200, gApp->mArtRes * aOfsY / 1200);
		g->PopState();
	}*/

	if ((aGeomAlpha > 0) && gApp->Is3DAccelerated())
	{
		float aBright = min(mDispLoadPct * 3.0, 1.0);
		g->PushState();
		g->SetColorizeImages(true);
		g->SetColor(Color((int)(aBright * 255), (int)(aBright * 255), (int)(aBright * 255), (int)(255 * aGeomAlpha)));
		g->DrawImage(IMAGE_LOADER_GEOM_GLOW, (int)((-1.0 - mRotation.GetOutVal()) * (1200 * gApp->mArtRes / 1200)), 0);
		g->PopState();
	}

	if (mLogoAlpha.GetOutVal() != 0)
	{
		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, (int)(mLogoAlpha.GetOutVal() * 255)));
		g->DrawImage(IMAGE_LOADER_POPCAP, mWidth / 2 - IMAGE_LOADER_POPCAP->mWidth / 2, 300 * gApp->mArtRes / 1200);
	}

	if (!SexyCache::Connected() || mLoaded)
	{
		if (!gApp->Is3DAccelerated())
		{
			float aPulse = sin(mUpdateCnt * 0.03f);
			aPulse = mLoaderAlpha.GetOutVal() * (aPulse * 0.5 * 0.5 * 0.5 + 0.75);
			g->SetColor(Color(255, 255, 255, (int)(aPulse * 255)));
			g->SetFont(FONT_MULTIPLIER);
			WriteCenteredLine(g, 850 * gApp->mArtRes / 1200, L"Loading...");
		}
	}
	else
	{
		g->SetColor(Color::White);
		g->SetFont(FONT_MULTIPLIER);
		WriteCenteredLine(g, 600 * gApp->mArtRes / 1200, L"Loading...");
	}

	/*if ((g3D != nullptr) && (mLoaderAlpha.GetOutVal() > 0))
	{
		SexyVertex2D aVertices[100];

		float aPct = 0;
		float aBaseStep = mDispLoadPct * (1.0f / 49.0f);
		int aStartRad = 180 * gApp->mArtRes / 1200;
		int aTop = 300 * gApp->mArtRes / 1200;
		int aCenterX = mWidth / 2;
		double aScreenCenterX = aCenterX + g->mTransX;
		int aRadStep = 60 * gApp->mArtRes / 1200;

		for (int i = 0; i < 50; i++)
		{
			float aStep = aBaseStep;
			if ((i == 0) || (i == 48))
				aStep = 1.0f / 49.0f;
			aStep *= 1.022f;

			float anAngle = SEXY_PI * aPct * 2 - SEXY_PI / 2;
			aPct += aStep;

			float aU;
			if ((i == 0) || (i == 48))
				aU = 0.0f;
			else if (i == 49)
				aU = 1.0f;
			else
				aU = 0.5f;

			float aSin = sin(anAngle);
			float aCos = cos(anAngle);
			int aRad = aStartRad;
			for (int j = 0; j < 2; j++)
			{
				float aDist = (float)aRad;
				aRad += aRadStep;
				float aCenterY = (float)(aTop + IMAGE_LOADER_POPCAP->mHeight / 2);
				aVertices[i * 2 + j] = SexyVertex2D(aDist * aCos + aScreenCenterX, aSin * aDist + aCenterY, aU, (float)j);
			}
		}

		g3D->SetTexture(0, IMAGE_LOADER_WHITEDOT);
		float aPulse = sin(mUpdateCnt * 0.03f);
		aPulse = mLoaderAlpha.GetOutVal() * (aPulse * 0.5 * 0.5 * 0.5 + 0.75);
		// 0x1C4 XYZRHW|DIFFUSE|SPECULAR|TEX1
		g3D->DrawPrimitiveEx(0x1C4, Graphics3D::PT_TriangleStrip, (SexyVertex*)aVertices, 98,
			Color(255, 255, 128, (int)(aPulse * 255)), 1, 0.0f, 0.0f);
	}

	if ((gApp->mTips.size() != 0) && (gApp->mTipIdx > 0))
	{
		double aAlpha = max(min(mDispLoadPct + mDispLoadPct - 0.15, 1.0), 0.0);
		g->SetColor(Color(255, 255, 255, (int)(mTipTextAlpha.GetOutVal() * 255 * aAlpha)));
		g->SetFont(FONT_LOADER_TIP);
		((ImageFont*)g->mFont)->PushLayerColor("GLOW", Color(64, 0, 32, 128));
		g->WriteString(gApp->mTips[(gApp->mTipIdx - 1) % gApp->mTips.size()], mWidth / 2, 1165 * gApp->mArtRes / 1200, -1, 0);
		((ImageFont*)g->mFont)->PopLayerColor("GLOW");
	}*/

	if (mLoaded)
		mHighestVirtFPS = max(mHighestVirtFPS, (float)gApp->mCurVFPS);
}
