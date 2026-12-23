#pragma once

#include "Common.h"
#include "Image.h"
#include "RenderDevice.h"

#define OPTIMIZE_SOFTWARE_DRAWING
#ifdef OPTIMIZE_SOFTWARE_DRAWING
extern bool gOptimizeSoftwareDrawing;
#endif

namespace Sexy
{
    const ulong MEMORYCHECK_ID = 0x4BEEFADE;

    class SexyAppBase;

    class MemoryImage : public Image, public RenderDevice
    {
    public:
        ulong* mBits;
        int mBitsChangedCount;

        ulong* mColorTable;
        uchar* mColorIndices;

        bool mForcedMode;
        bool mHasTrans;
        bool mHasAlpha;
        bool mIsVolatile;
        bool mPurgeBits;
        bool mWantPal;
        bool mDither16;

        ulong* mNativeAlphaData;
        uchar* mRLAlphaData;
        uchar* mRLAdditiveData;

        bool mBitsChanged;
        SexyAppBase* mApp;

        struct TriRep
        {
            struct Tri
            {
                struct Point
                {
                    float u;
                    float v;
                };

                union
                {
                    struct
                    {
                        Point p0;
                        Point p1;
                        Point p2;
                    };

                    Point p[3];
                };
            };

            struct Level
            {
                struct Region
                {
                    Rect mRect;
                    std::vector<Tri> mTris;
                };
                int mDetailX;
                int mDetailY;
                int mRegionWidth;
                int mRegionHeight;
                std::vector<Region> mRegions;
            };
            std::vector<Level> mLevels;
        };

        TriRep mNormalTriRep;
        TriRep mAdditiveTriRep;

    private:
        void Init();

    public:
	    virtual void* GetNativeAlphaData(NativeDisplay *theNative);
	    virtual uchar* GetRLAlphaData();
	    virtual uchar* GetRLAdditiveData(NativeDisplay *theNative);
        virtual void PurgeBits();
        // TODO: Implement
	    virtual void ReInit();

        virtual void BitsChanged();
        virtual void CommitBits();

        // TODO: Implement

        void NormalBlt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor);
        void AdditiveBlt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor);

        // TODO: Implement

        void SlowStretchBlt(Image* theImage, const Rect& theDestRect, const FRect& theSrcRect, const Color& theColor, int theDrawMode);
        void FastStretchBlt(Image* theImage, const Rect& theDestRect, const FRect& theSrcRect, const Color& theColor, int theDrawMode);
        bool BltRotatedClipHelper(float &theX, float &theY, const Rect &theSrcRect, const Rect &theClipRect, double theRot, FRect &theDestRect, float theRotCenterX, float theRotCenterY);
        bool StretchBltClipHelper(const Rect &theSrcRect, const Rect &theClipRect, const Rect &theDestRect, FRect &theSrcRectOut, Rect &theDestRectOut);
        bool StretchBltMirrorClipHelper(const Rect &theSrcRect, const Rect &theClipRect, const Rect &theDestRect, FRect &theSrcRectOut, Rect &theDestRectOut);

        // TODO: Implement

        void BltMatrixHelper(Image* theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect &theSrcRect, void *theSurface, int theBytePitch, int thePixelFormat, bool blend);

        // TODO: Implement

    public:
        MemoryImage();
        MemoryImage(SexyAppBase* theApp);
        MemoryImage(const MemoryImage& theMemoryImage);
        virtual ~MemoryImage();

	    virtual void Clear();

        virtual void Create(int theWidth, int theHeight);
        virtual void SetBits(ulong* theBits, int theWidth, int theHeight, bool commitBits = true);

        MemoryImage *AsMemoryImage() override;

        HRenderContext CreateContext(Image *theImage, const HRenderContext &theContext) override;
        void DeleteContext(const HRenderContext &context) override;
        void SetCurrentContext(const HRenderContext &context) override;

        void PushState() override;
        void PopState() override;

        void ClearRect(const Rect &theRect) override;
        void FillRect(const Rect& theRect, const Color& theColor, int theDrawMode) override;

        void Blt(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode) override;
        void BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect &theClipRect, const Color& theColor, int theDrawMode) override;
        void BltStretched(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, bool fastStretch, bool mirror) override;
        void BltRotated(Image *theImage, float theX, float theY, const Rect &theSrcRect, const Rect &theClipRect, const Color &theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY) override;
        void BltMatrix(Image *theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect &theClipRect, const Color &theColor, int theDrawMode, const Rect &theSrcRect, bool blend) override;
        void BltMirror(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode) override;

        virtual ulong* GetBits();

        virtual void SetImageMode(bool hasTrans, bool hasAlpha);
        virtual void SetVolatile(bool isVolatile);

        virtual bool BuildTriRep(TriRep* rep, bool additive, bool force);
        virtual bool BuildTriReps(bool force);

        virtual bool Palletize();
    };
}