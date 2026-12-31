#pragma once

#include "Common.h"

namespace Sexy
{
    class SexyAxes3;
    class SexyCoords3;

    class SexyVector2
    {
    public:
        float x, y;

    public:
        SexyVector2() : x(0), y(0) { }
        SexyVector2(float theX, float theY) : x(theX), y(theY) { }

        float Dot(const SexyVector2 &v) const { return x*v.x + y*v.y; }
        SexyVector2 operator+(const SexyVector2 &v) const { return SexyVector2(x+v.x, y+v.y); }
        SexyVector2 operator-(const SexyVector2 &v) const { return SexyVector2(x-v.x, y-v.y); }
        SexyVector2 operator-() const { return SexyVector2(-x, -y); }
        SexyVector2 operator*(float t) const { return SexyVector2(t*x, t*y); }
        SexyVector2 operator/(float t) const { return SexyVector2(x/t, y/t); }
        void operator+=(const SexyVector2 &v) { x+=v.x; y+=v.y; }
        void operator-=(const SexyVector2 &v) { x-=v.x; y-=v.y; }
        void operator*=(float t) { x*=t; y*=t; }
        void operator/=(float t) { x/=t; y/=t; }

        bool operator==(const SexyVector2 &v) { return x==v.x && y==v.y; }
        bool operator!=(const SexyVector2 &v) { return x!=v.x || y!=v.y; }

        float Magnitude() const { return sqrtf(x*x + y*y); }
        float MagnitudeSquared() const { return x*x+y*y; }

        SexyVector2 Normalize() const
        {
            float aMag = Magnitude();
            return aMag!=0 ? (*this)/aMag : *this;
        }

        SexyVector2 Perp() const
        {
            return SexyVector2(-y, x);
        }
    };

    class SexyVector3
    {
    public:
        float x, y, z;

    public:
        SexyVector3() : x(0), y(0), z(0) {}
        SexyVector3(float theX, float theY, float theZ) : x(theX), y(theY), z(theZ) { }

        float Dot(const SexyVector3 &v) const { return x*v.x + y*v.y + z*v.z; }
        SexyVector3 Cross(const SexyVector3 &v) const { return SexyVector3(y*v.z - z*v.y, z*v.x - x*v.z, x*v.y - y*v.x); }
        SexyVector3 operator+(const SexyVector3 &v) const { return SexyVector3(x+v.x, y+v.y, z+v.z); }
        SexyVector3 operator-(const SexyVector3 &v) const { return SexyVector3(x-v.x, y-v.y, z-v.z); }
        SexyVector3 operator*(float t) const { return SexyVector3(t*x, t*y, t*z); }
        SexyVector3 operator*(const SexyVector3& v) const { return SexyVector3(v.x * x, v.y * y, v.z * z); }
        SexyVector3 operator/(float t) const { return SexyVector3(x/t, y/t, z/t); }
        SexyVector3 operator/(const SexyVector3& v) const { return SexyVector3(x / v.x, y / v.y, z / v.z); }
        float Magnitude() const { return sqrtf(x*x + y*y + z*z); }

        SexyVector3 Normalize() const
        {
            float aMag = Magnitude();
            return aMag!=0 ? (*this)/aMag : *this;
        }

        SexyVector3 Enter(const SexyAxes3& inAxes) const;
        SexyVector3 Enter(const SexyCoords3& inCoords);
        SexyVector3 Leave(const SexyCoords3& inCoords);
        SexyVector3 Leave(const SexyAxes3& inAxes);

        bool ApproxEquals(const SexyVector3& inV, float inTol);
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
        SexyVertex2D(float x, float y, float u, float v);
        SexyVertex2D(float x, float y, float u, float v, uint color);

        // TODO: Implement
    };

    class SexyVertex2DDT : public SexyVertex2D
    {
    public:
        float u2, v2;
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
