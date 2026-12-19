#pragma once

#include "Common.h"
#include "RenderDevice.h"

namespace Sexy
{
    class D3DInterface : public RenderDevice3D
    {
    public:
        D3DInterface();
        virtual ~D3DInterface();

        HRenderContext CreateContext(Image *theImage, const HRenderContext &theContext) override;
        void DeleteContext(const HRenderContext &context) override;
        void SetCurrentContext(const HRenderContext &context) override;

        void PushState() override;
        void PopState() override;

        void ClearRect(const Rect &theRect) override;
        void FillRect(const Rect &theRect, const Color &theColor, int theDrawMode) override;

        void Blt(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode) override;
        void BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect &theClipRect, const Color& theColor, int theDrawMode) override;
        void BltStretched(Image *theImage, const Rect &theDestRect, const Rect &theSrcRect, const Rect &theClipRect, const Color &theColor, int theDrawMode, bool fastStretch, bool unknown) override;
        void BltRotated(Image *theImage, float theX, float theY, const Rect &theSrcRect, const Rect &theClipRect, const Color &theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY) override;
        void BltMatrix(Image *theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect &theClipRect, const Color &theColor, int theDrawMode, const Rect &theSrcRect, bool blend) override;
        void BltMirror(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode) override;

        void Cleanup() override;

        bool SceneBegun() override;

        void RemoveImageRenderData(MemoryImage *theImage) override;

        IUnknown *GetBackBufferSurface() override;

        bool SetRenderTargetSurface(IUnknown *surface) override;

        bool RecoverImageBitsFromRenderData(MemoryImage *theImage) override;

        bool Load3DObject(D3DObject *theObject) override;

        static std::string sErrorString;
    };
}
