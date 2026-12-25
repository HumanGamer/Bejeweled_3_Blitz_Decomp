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

void GraphicsRecorder::ExecuteOperations(Graphics *g, int theTimestamp)
{
    // TODO: Implement
}

void GraphicsRecorder::ClearOperationsTo(int theTimestampTo)
{
    // TODO: Implement
}

void GraphicsRecorder::ClearOperationsFrom(int theTimestampFrom)
{
    // TODO: Implement
}

int GraphicsRecorder::GetFirstOperationTimestamp()
{
    if (mGraphicsOperations.empty())
        return -1;

    return mGraphicsOperations.front().mTimestamp;
}

int GraphicsRecorder::GetLastOperationTimestamp()
{
    if (mGraphicsOperations.empty())
        return -1;

    return mGraphicsOperations.back().mTimestamp;
}
