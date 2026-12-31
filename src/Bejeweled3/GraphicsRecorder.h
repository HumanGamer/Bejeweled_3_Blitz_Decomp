#pragma once

#include <Common.h>
#include <deque>

#include "Color.h"
#include "Image.h"
#include "Rect.h"

namespace Sexy
{
    class Transform;
    class Graphics;

    class GraphicsOperation
    {
    public:
        int mTimestamp;
        int mType;
        Image* mImage;
        TRect<double> mDestRect; // TODO: Should this be FRect? or maybe DRect?
        Rect mSrcRect;
        Color mColor;
        int mDrawMode;
        float mFloat;
        TRect<double> mFRect; // TODO: Should this be FRect? or maybe DRect?

        // TODO: Implement
    };

    class GraphicsRecorder
    {
    public:
        int mTimestamp;
        bool mIgnoreDraws;
        bool mRecordDraws;
        std::deque<GraphicsOperation> mGraphicsOperations;

    public:
        GraphicsRecorder();
        virtual ~GraphicsRecorder();

        void DrawImageF(Graphics* g, Image* theImage, float theX, float theY);
        void DrawImage(Graphics* g, Image* theImage, int theX, int theY);
        void DrawImage(Graphics* g, Image* theImage, int theX, int theY, int theStretchedWidth, int theStretchedHeight);
        void DrawImage(Graphics* g, Image* theImage, int theX, int theY, const Rect& theSrcRect);
        void DrawImage(Graphics* g, Image* theImage, const Rect& theDestRect, const Rect& theSrcRect);
        void DrawImageCel(Graphics* g, Image* theImageStrip, int theX, int theY, int theCel);
        void DrawImageCel(Graphics* g, Image* theImageStrip, const Rect& theDestRect, int theCel);
        void DrawImageRotated(Graphics* g, Image* theImage, int theX, int theY, double theRot, int theRotCenterX, int theRotCenterY, const Rect* theSrcRect);
        void DrawImageTransformHelper(Graphics* g, Image* theImage, const Transform& theTransform, const Rect& theSrcRect, float theX, float theY, bool useFloat);
        void DrawImageTransform(Graphics* g, Image* theImage, const Transform& theTransform, float theX, float theY);
        void DrawImageTransform(Graphics* g, Image* theImage, const Transform& theTransform, const Rect& theSrcRect, float theX, float theY);
        void DrawImageTransformF(Graphics* g, Image* theImage, const Transform& theTransform, float theX, float theY);
        void DrawImageTransformF(Graphics* g, Image* theImage, const Transform& theTransform, const Rect& theSrcRect, float theX, float theY);

        void SetScale(Graphics* g, float theScaleX, float theScaleY, float theOrigX, float theOrigY);

        // TODO: Implement
        void ExecuteOperations(Graphics* g, int theTimestamp);

        void ClearOperationsTo(int theTimestampTo);
        void ClearOperationsFrom(int theTimestampFrom);

        int GetFirstOperationTimestamp();
        int GetLastOperationTimestamp();
    };

    extern GraphicsRecorder* gGR;
}
