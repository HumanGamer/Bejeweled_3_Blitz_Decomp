#include "SexyMatrix.h"

using namespace Sexy;

SexyMatrix3::SexyMatrix3()
{
    // TODO: Implement
}

void SexyMatrix3::ZeroMatrix()
{
    // TODO: Implement
}

void SexyMatrix3::LoadIdentity()
{
    // TODO: Implement
}

SexyMatrix4::SexyMatrix4(float, float, float, float, float, float, float, float, float, float, float, float, float, float, float, float)
{
    // TODO: Implement
}

void SexyMatrix4::LoadIdentity()
{
    // TODO: Implement
}

SexyTransform2D::SexyTransform2D()
{
    // TODO: Implement
}

SexyTransform2D::SexyTransform2D(bool loadIdentity)
{
    // TODO: Implement
}

SexyTransform2D::SexyTransform2D(const SexyMatrix3 &theMatrix)
{
    // TODO: Implement
}

void SexyTransform2D::Translate(float tx, float ty)
{
    // TODO: Implement
}

void SexyTransform2D::Scale(float sx, float sy)
{
    // TODO: Implement
}

Transform::Transform() : mMatrix(false)
{
    Reset();
}

void Transform::CalcMatrix() const
{
    // TODO: Implement
}

void Transform::MakeComplex()
{
    // TODO: Implement
}

void Transform::Reset()
{
    mNeedCalcMatrix = true;
    mComplex = false;
    mTransX1 = mTransY1 = 0;
    mTransX2 = mTransY2 = 0;
    mScaleX = mScaleY = 1;
    mRot = 0;
    mHaveRot = false;
    mHaveScale = false;
}

void Transform::Translate(float tx, float ty)
{
    // TODO: Implement
}

void Transform::RotateRad(float rot)
{
    // TODO: Implement
}

void Transform::RotateDeg(float rot)
{
    // TODO: Implement
}

void Transform::Scale(float sx, float sy)
{
    // TODO: Implement
}

const SexyTransform2D &Transform::GetMatrix() const
{
    CalcMatrix();
    return mMatrix;
}
