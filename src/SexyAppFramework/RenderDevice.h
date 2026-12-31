#pragma once

#include "Color.h"
#include "Common.h"
#include "DDInterface.h"
#include "Graphics.h"

namespace Sexy
{
    struct HRenderContext;
    class DDInterface;

    class RenderDevice
    {
    public:
        struct Span
        {
            int mY;
            int mX;
            int mWidth;
        };

    public:
        virtual RenderDevice3D* Get3D() = 0;
        virtual bool CanFillPoly() = 0;
        virtual HRenderContext CreateContext(Image* theImage, const HRenderContext& theContext) = 0;
        virtual void DeleteContext(const HRenderContext& context) = 0;
        virtual void SetCurrentContext(const HRenderContext& context) = 0;
        virtual HRenderContext GetCurrentContext() const = 0;
        virtual void PushState() = 0;
        virtual void PopState() = 0;
        virtual void ClearRect(const Rect& theRect) = 0;
        virtual void FillRect(const Rect& theRect, const Color& theColor, int theDrawMode) = 0;
        virtual void FillScanLinesWithCoverage(Span* theSpans, int theSpanCount, const Color& theColor, int theDrawMode, const BYTE* theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight) = 0;
        virtual void FillPoly(const Point theVertices[], int theNumVertices, const Rect* theClipRect, const Color& theColor, int theDrawMode, int tx, int ty) = 0;
        virtual void DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor, int theDrawMode, bool theAntiAlias) = 0;
        virtual void Blt(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode) = 0;
        virtual void BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect &theClipRect, const Color& theColor, int theDrawMode) = 0;
        virtual void BltRotated(Image* theImage, float theX, float theY, const Rect &theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY) = 0;
        virtual void BltMatrix(Image* theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect& theClipRect, const Color& theColor, int theDrawMode, const Rect &theSrcRect, bool blend) = 0;
        virtual void BltTriangles(Image* theTexture, const SexyVertex2D theVertices[][3], int theNumTriangles, const Color& theColor, int theDrawMode, float tx, float ty, bool blend, const Rect* theClipRect) = 0;
        virtual void BltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode) = 0;
        virtual void BltStretched(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, const Rect& theClipRect, const Color& theColor, int theDrawMode, bool fastStretch, bool mirror) = 0;
        virtual void DrawRect(const Rect& theRect, const Color& theColor, int theDrawMode);
        virtual void FillScanLines(Span* theSpans, int theSpanCount, const Color& theColor, int theDrawMode);
    };

    class RenderDevice3D : public RenderDevice
    {
    public:
        enum ECapsFlags
        {
            CAPF_PixelShaders = 0x2,
            CAPF_VertexShaders = 0x4,
            CAPF_ImageRenderTargets = 0x8,
            CAPF_AutoWindowedVSync = 0x10,
            CAPF_CubeMaps = 0x20,
            CAPF_VolumeMaps = 0x40,
        };

        enum EInfoString
        {
            INFOSTRING_Adapter = 0,
            INFOSTRING_DrvProductVersion = 1,
            INFOSTRING_DisplayMode = 2,
            INFOSTRING_BackBuffer = 3,
            INFOSTRING_TextureMemory = 4,
            INFOSTRING_DrvResourceManager = 5,
          };

        virtual ECapsFlags GetCapsFlags() = 0;

        virtual bool InitFromDDInterface(DDInterface* ddInterface, DDInterface::EResult* result, bool testOnly, bool* is3DRecommended) = 0;
        virtual void Cleanup() = 0;
        virtual bool Flush(ulong flags) = 0;
        virtual bool Present(const RECT* src, const RECT* dst) = 0;

        virtual std::string GetInfoString(EInfoString infoType) = 0;
        virtual void GetBackBufferDimensions(ulong& width, ulong& height) = 0;
        virtual bool SceneBegun() = 0;

        virtual void RemoveImageRenderData(MemoryImage* theImage) = 0;

        virtual IUnknown* GetBackBufferSurface() = 0;
        virtual IUnknown* CreateSurface(int width, int height, bool flush, bool forceARGB8) = 0;
        virtual bool CanBltSurface(bool unknown) = 0; // TODO: Figure out argument name
        virtual void BltSurface(IUnknown* surface, const Rect& src, const Rect& dst) = 0;
        virtual bool SetRenderTargetSurface(IUnknown* surface) = 0;

        virtual void ClearColorBuffer(const Color& color) = 0;

        virtual bool RecoverImageBitsFromRenderData(MemoryImage* theImage) = 0;

        virtual bool Load3DObject(D3DObject* theObject) = 0;
    };

    class NullRenderDevice : public RenderDevice
    {
    public:
        RenderDevice3D *Get3D() override { return nullptr; }
        bool CanFillPoly() override { return false; }
        HRenderContext CreateContext(Image *theImage, const HRenderContext &theContext) override { return HRenderContext(0); }
        void DeleteContext(const HRenderContext &context) override {}
        void SetCurrentContext(const HRenderContext &context) override {}
        HRenderContext GetCurrentContext() const override { return HRenderContext(0); }

        void PushState() override {}
        void PopState() override {}

        void ClearRect(const Rect &theRect) override {}
        void FillRect(const Rect &theRect, const Color &theColor, int theDrawMode) override {}
        void FillScanLinesWithCoverage(Span *theSpans, int theSpanCount, const Color &theColor, int theDrawMode, const BYTE *theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight) override {}
        void FillPoly(const Point theVertices[], int theNumVertices, const Rect *theClipRect, const Color &theColor, int theDrawMode, int tx, int ty) override {}
        void DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color &theColor, int theDrawMode, bool theAntiAlias) override {}
        void Blt(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode) override {}
        void BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect &theClipRect, const Color& theColor, int theDrawMode) override {}
        void BltRotated(Image *theImage, float theX, float theY, const Rect &theSrcRect, const Rect &theClipRect, const Color &theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY) override {}
        void BltMatrix(Image *theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect &theClipRect, const Color &theColor, int theDrawMode, const Rect &theSrcRect, bool blend) override {}
        void BltTriangles(Image *theTexture, const SexyVertex2D theVertices[][3], int theNumTriangles, const Color &theColor, int theDrawMode, float tx, float ty, bool blend, const Rect *theClipRect) override {}
        void BltMirror(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode) override {}
        void BltStretched(Image *theImage, const Rect &theDestRect, const Rect &theSrcRect, const Rect &theClipRect, const Color &theColor, int theDrawMode, bool fastStretch, bool unknown) override {}
    };
}
