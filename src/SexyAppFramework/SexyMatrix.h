#pragma once

#include "Common.h"

namespace Sexy
{
    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    class SexyMatrix3
    {
    public:
        // TODO: Implement

    public:
        SexyMatrix3();
        void ZeroMatrix();
        void LoadIdentity();

        // TODO: Implement
    };

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    class SexyMatrix4
    {
    public:
        // TODO: Implement

    public:
        SexyMatrix4(float,float,float,float,float,float,float,float,float,float,float,float,float,float,float,float);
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

        // TODO: Implement

        void Scale(float sx, float sy);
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

	    const SexyTransform2D& GetMatrix() const;
    };
}