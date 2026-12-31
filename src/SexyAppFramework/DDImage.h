#pragma once

#include "Common.h"
#include "MemoryImage.h"

#include <ddraw.h>

#include "SharedImage.h"
#include "Rect.h"
#include "Color.h"

namespace Sexy
{
    class IDXSurface;
    class DDInterface;

    class DDImage : public MemoryImage
    {
    protected:
        void DeleteAllNonSurfaceData();
    public:
        DDInterface* mDDInterface;
        bool mSurfaceSet;
        bool mNoLock;
        bool mWantDDSurface;
        bool mDrawToBits;
        IDXSurface* mSurface;
        int mLockCount;
        DDSURFACEDESC mLockedSurfaceDesc;

    private:
        void Init();

    public:

        // TODO: Implement

	    IDXSurface* GetSurface();
	    void BitsChanged() override;
        void CommitBits() override;

        ulong *GetBits() override;

        void FillRect(const Rect &theRect, const Color &theColor, int theDrawMode) override;

        virtual void NormalFillRect(const Rect& theRect, const Color& theColor);
        virtual void AdditiveFillRect(const Rect& theRect, const Color& theColor);
        virtual void NormalBlt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor);
        virtual void AdditiveBlt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor);
        virtual void NormalDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor);
        virtual void AdditiveDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor);
        virtual void NormalDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor);
        virtual void AdditiveDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor);

        // TODO: Implement

        virtual void NormalBltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor);
        virtual void AdditiveBltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor);

        // TODO: Implement

    public:
        DDImage();
        DDImage(DDInterface* ddInterface);
        virtual ~DDImage();

        virtual bool LockSurface();
        virtual bool UnlockSurface();

        virtual void SetSurface(LPDIRECTDRAWSURFACE theSurface);

        // TODO: Implement

        void FillScanLinesWithCoverage(Span *theSpans, int theSpanCount, const Color &theColor, int theDrawMode, const BYTE *theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight) override;
        void DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color &theColor, int theDrawMode, bool theAntiAlias) override;
        void Blt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode) override;
        void BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect &theClipRect, const Color& theColor, int theDrawMode) override;
        void BltStretched(Image *theImage, const Rect &theDestRect, const Rect &theSrcRect, const Rect &theClipRect, const Color &theColor, int theDrawMode, bool fastStretch, bool mirror) override;
        void BltRotated(Image *theImage, float theX, float theY, const Rect &theSrcRect, const Rect &theClipRect, const Color &theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY) override;
        void BltMatrix(Image *theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect &theClipRect, const Color &theColor, int theDrawMode, const Rect &theSrcRect, bool blend) override;
        void BltMirror(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode) override;
        void BltTriangles(Image *theTexture, const SexyVertex2D theVertices[][3], int theNumTriangles, const Color &theColor, int theDrawMode, float tx, float ty, bool blend, const Rect *theClipRect) override;

        // TODO: Implement

        static DDImage* ReadFromCache(const std::string& aPath, const std::string &aVariant);
        virtual void WriteToCache(const std::string& aPath, const std::string &aVariant);
    };
}
