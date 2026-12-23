#include "GraphicsRecorder.h"

using namespace Sexy;

GraphicsRecorder* Sexy::gGR = nullptr;

GraphicsRecorder::GraphicsRecorder()
{
    mIgnoreDraws = false;
    mRecordDraws = false;
    mTimestamp = 0;
}

GraphicsRecorder::~GraphicsRecorder() = default;

void GraphicsRecorder::DrawImage(Graphics *g, Image *theImage, int theX, int theY)
{
    // TODO: Implement
}

void GraphicsRecorder::DrawImageCel(Graphics *g, Image *theImageStrip, int theX, int theY, int theCel)
{
    // TODO: Implement
}
