#pragma once

#include "Common.h"

namespace Sexy
{
    class SexyVector2
    {
    public:
        float x, y;

    public:
        // TODO: Implement
    };

    class SexyVector3
    {
    public:
        float x, y, z;

    public:
        // TODO: Implement
    };

    // TODO: It's possible these vertex classes should be with graphics code
    class SexyVertex
    {
        // TODO: Implement
    };

    class SexyVertex2D : public SexyVertex
    {
    public:
        float x, y, z;
        float rhw;
        uint color;
        uint specular;
        float u, v;

    public:
        SexyVertex2D();
        SexyVertex2D(float x, float y, float u, float v, uint color);

        // TODO: Implement
    };

    class SexyVertex3D : public SexyVertex
    {
    public:
        float x, y, z;
        uint color;
        float u, v;

    public:
        // TODO: Implement
    };
}
