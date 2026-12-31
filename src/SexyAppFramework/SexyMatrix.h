#pragma once

#include "Common.h"
#include "Point.h"
#include "SexyVector.h"

namespace Sexy
{
    class SexyVector3;

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    class SexyMatrix3
    {
    public:
        union
        {
            float m[3][3];
            struct
            {
                float m00, m01, m02;
                float m10, m11, m12;
                float m20, m21, m22;
            };
        };

    public:
        SexyMatrix3();
        void ZeroMatrix();
        void LoadIdentity();


        SexyVector2 operator*(const SexyVector2 &theVec) const;
        SexyVector3 operator*(const SexyVector3 &theVec) const;
        SexyMatrix3 operator*(const SexyMatrix3 &theMat) const;
        const SexyMatrix3& operator*=(const SexyMatrix3 &theMat);
    };

    extern float GetMatrixScale(const SexyMatrix3& theMatrix);
    extern DPoint TransformFPoint(const SexyMatrix3& theMatrix, const DPoint& thePoint);

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    class SexyMatrix4
    {
    public:
        union
        {
            float m[4][4];
            struct
            {
                float m00;
                float m01;
                float m02;
                float m03;
                float m10;
                float m11;
                float m12;
                float m13;
                float m20;
                float m21;
                float m22;
                float m23;
                float m30;
                float m31;
                float m32;
                float m33;
            };
        };

    public:
        SexyMatrix4();
        SexyMatrix4(float in00, float in01, float in02, float in03,
                    float in10, float in11, float in12, float in13,
                    float in20, float in21, float in22, float in23,
                    float in30, float in31, float in32, float in33);
        void LoadIdentity();
        // TODO: Implement
    };

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    class SexyTransform2D : public SexyMatrix3
    {
    public:
        SexyTransform2D();
        SexyTransform2D(bool loadIdentity);
        SexyTransform2D(const SexyMatrix3& theMatrix);

        // TODO: Implement

        void Translate(float tx, float ty);

        // Rotate has been replaced by RotateRad.
        // NOTE:  If you had Rotate(angle) you should now use RotateRad(-angle).
        // This is to make positive rotations go counter-clockwise when using screen coordinates.
        void RotateRad(float rot);
        void RotateDeg(float rot);
        void Scale(float sx, float sy);
    };

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    class SexyTransform3D : public SexyMatrix4
    {
    public:
        SexyTransform3D();
    };

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    class Transform
    {
    protected:
        mutable SexyTransform2D mMatrix;
        mutable bool mNeedCalcMatrix;
        void MakeComplex();
        void CalcMatrix() const;

    public:
        bool mComplex, mHaveRot, mHaveScale;
        float mTransX1, mTransY1, mTransX2, mTransY2;
        float mScaleX, mScaleY;
        float mRot;

    public:
        Transform();

	    void Reset();

        void Translate(float tx, float ty);
        void RotateRad(float rot);
        void RotateDeg(float rot);
        void Scale(float sx, float sy);

        void SetMatrix(const SexyTransform2D& theMatrix);
	    const SexyTransform2D& GetMatrix() const;
    };
}
