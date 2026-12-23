#pragma once

#include <Common.h>
#include <deque>

#include "Color.h"
#include "Image.h"
#include "Rect.h"

namespace Sexy
{
    class Graphics;

    class GraphicsOperation
    {
    public:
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

        void DrawImage(Graphics* g, Image* theImage, int theX, int theY);
        void DrawImageCel(Graphics* g, Image* theImageStrip, int theX, int theY, int theCel);

        // TODO: Implement
    };

    extern GraphicsRecorder* gGR;
}
