#include "D3DInterface.h"

#include "Graphics.h"

using namespace Sexy;

std::string D3DInterface::sErrorString;

bool gD3DInterfacePreDrawError = false;

D3DInterface::D3DInterface()
{
    // TODO: Implement
}

D3DInterface::~D3DInterface()
{
    // TODO: Implement
}

RenderDevice3D *D3DInterface::Get3D()
{
    return this;
}

bool D3DInterface::CanFillPoly()
{
    return true;
}

HRenderContext D3DInterface::CreateContext(Image *theImage, const HRenderContext &theContext)
{
    // TODO: Implement
    return {0};
}

void D3DInterface::DeleteContext(const HRenderContext &context)
{
    // TODO: Implement
}

void D3DInterface::SetCurrentContext(const HRenderContext &context)
{
    // TODO: Implement
}

HRenderContext D3DInterface::GetCurrentContext() const
{
    // TODO: Implement
    return HRenderContext(0);
}

void D3DInterface::PushState()
{
    // TODO: Implement
}

void D3DInterface::PopState()
{
    // TODO: Implement
}

void D3DInterface::ClearRect(const Rect &theRect)
{
    // TODO: Implement
}

void D3DInterface::FillRect(const Rect &theRect, const Color &theColor, int theDrawMode)
{
    // TODO: Implement
}

void D3DInterface::FillScanLinesWithCoverage(Span *theSpans, int theSpanCount, const Color &theColor, int theDrawMode, const BYTE *theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight)
{
    // TODO: Implement
}

void D3DInterface::FillPoly(const Point theVertices[], int theNumVertices, const Rect *theClipRect, const Color &theColor, int theDrawMode, int tx, int ty)
{
    // TODO: Implement
}

void D3DInterface::DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color &theColor, int theDrawMode, bool theAntiAlias)
{
    // TODO: Implement
}

void D3DInterface::Blt(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode)
{
    // TODO: Implement
}

void D3DInterface::BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect &theClipRect, const Color& theColor, int theDrawMode)
{
    // TODO: Implement
}

void D3DInterface::BltStretched(Image *theImage, const Rect &theDestRect, const Rect &theSrcRect, const Rect &theClipRect, const Color &theColor, int theDrawMode, bool fastStretch, bool unknown)
{
    // TODO: Implement
}

void D3DInterface::BltRotated(Image *theImage, float theX, float theY, const Rect &theSrcRect, const Rect &theClipRect, const Color &theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY)
{
    // TODO: Implement
}

void D3DInterface::BltMatrix(Image *theImage, float x, float y, const SexyMatrix3 &theMatrix, const Rect &theClipRect, const Color &theColor, int theDrawMode, const Rect &theSrcRect, bool blend)
{
    // TODO: Implement
}

void D3DInterface::BltTriangles(Image *theTexture, const SexyVertex2D theVertices[][3], int theNumTriangles, const Color &theColor, int theDrawMode, float tx, float ty, bool blend, const Rect *theClipRect)
{
    // TODO: Implement
}

void D3DInterface::BltMirror(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode)
{
    // TODO: Implement
}

void D3DInterface::Cleanup()
{
    // TODO: Implement
}

bool D3DInterface::SceneBegun()
{
    // TODO: Implement
    return false;
}

void D3DInterface::RemoveImageRenderData(MemoryImage *theImage)
{
    // TODO: Implement
}

IUnknown *D3DInterface::GetBackBufferSurface()
{
    // TODO: Implement
    return nullptr;
}

bool D3DInterface::SetRenderTargetSurface(IUnknown *surface)
{
    // TODO: Implement
    return false;
}

bool D3DInterface::RecoverImageBitsFromRenderData(MemoryImage *theImage)
{
    // TODO: Implement
    return false;
}

bool D3DInterface::Load3DObject(D3DObject *theObject)
{
    // TODO: Implement
    return false;
}
