#include "SexyMatrix.h"

#include "Point.h"
#include "SexyVector.h"

using namespace Sexy;

SexyMatrix3::SexyMatrix3() {}

void SexyMatrix3::ZeroMatrix()
{
    m00 = m01 = m02 =
    m10 = m11 = m12 =
    m20 = m21 = m22 = 0;
}

void SexyMatrix3::LoadIdentity()
{
    m01	= m02 = m10 = m12 = m20 = m21 = 0;
    m00 = m11 = m22 = 1;
}

SexyVector2 SexyMatrix3::operator*(const SexyVector2 &theVec) const
{
    return SexyVector2(
        m00*theVec.x + m01*theVec.y + m02,
        m10*theVec.x + m11*theVec.y + m12);
}

SexyVector3 SexyMatrix3::operator*(const SexyVector3 &theVec) const
{
    return SexyVector3(
        m00*theVec.x + m01*theVec.y + m02*theVec.z,
        m10*theVec.x + m11*theVec.y + m12*theVec.z,
        m20*theVec.x + m21*theVec.y + m22*theVec.z);
}

SexyMatrix3 SexyMatrix3::operator*(const SexyMatrix3 &theMat) const
{
    SexyMatrix3 aResult;

    for(int i=0; i<3; i++)
    {
        for(int j=0; j<3; j++)
        {
            float x = 0;
            for(int k=0; k<3; k++)
                x += m[i][k]*theMat.m[k][j];

            aResult.m[i][j] = x;
        }
    }

    return aResult;
}

const SexyMatrix3& SexyMatrix3::operator*=(const SexyMatrix3 &theMat)
{
    return operator=(operator*(theMat));
}

float Sexy::GetMatrixScale(const SexyMatrix3& theMatrix)
{
    float aScaleX = sqrtf(theMatrix.m00 * theMatrix.m00 + theMatrix.m01 * theMatrix.m01);
    float aScaleY = sqrtf(theMatrix.m10 * theMatrix.m10 + theMatrix.m11 * theMatrix.m11);
    return aScaleX * aScaleY;
}

DPoint Sexy::TransformFPoint(const SexyMatrix3& theMatrix, const DPoint& thePoint)
{
    SexyVector2 aVector = theMatrix * SexyVector2((float)thePoint.mX, (float)thePoint.mY);
    return DPoint(aVector.x, aVector.y);
}

SexyMatrix4::SexyMatrix4() {}

SexyMatrix4::SexyMatrix4(float in00, float in01, float in02, float in03,
                         float in10, float in11, float in12, float in13,
                         float in20, float in21, float in22, float in23,
                         float in30, float in31, float in32, float in33)
{
    m[0][0] = in00; m[0][1] = in01; m[0][2] = in02; m[0][3] = in03;
    m[1][0] = in10; m[1][1] = in11; m[1][2] = in12; m[1][3] = in13;
    m[2][0] = in20; m[2][1] = in21; m[2][2] = in22; m[2][3] = in23;
    m[3][0] = in30; m[3][1] = in31; m[3][2] = in32; m[3][3] = in33;
}

void SexyMatrix4::LoadIdentity()
{
    m[3][2] = 0.0;
    m[3][1] = 0.0;
    m[3][0] = 0.0;
    m[2][3] = 0.0;
    m[2][1] = 0.0;
    m[2][0] = 0.0;
    m[1][3] = 0.0;
    m[1][2] = 0.0;
    m[1][0] = 0.0;
    m[0][3] = 0.0;
    m[0][2] = 0.0;
    m[0][1] = 0.0;
    m[3][3] = 1.0;
    m[2][2] = 1.0;
    m[1][1] = 1.0;
    m[0][0] = 1.0;
}

SexyTransform2D::SexyTransform2D()
{
    LoadIdentity();
}

SexyTransform2D::SexyTransform2D(bool loadIdentity)
{
    if (loadIdentity)
        LoadIdentity();
}

SexyTransform2D::SexyTransform2D(const SexyMatrix3 &theMatrix) : SexyMatrix3(theMatrix) {}

void SexyTransform2D::Translate(float tx, float ty)
{
    SexyMatrix3 aMat;
    aMat.LoadIdentity();
    aMat.m02 = tx;
    aMat.m12 = ty;
    aMat.m22 = 1;

    *this = aMat * (*this);
}

void SexyTransform2D::RotateRad(float rot)
{
    SexyMatrix3 aMat;
    aMat.LoadIdentity();

    float sinRot = -sinf(rot);
    float cosRot = cosf(rot);

    aMat.m00 = cosRot;
    aMat.m01 = -sinRot;
    aMat.m10 = sinRot;
    aMat.m11 = cosRot;

    *this = aMat * (*this);
}

void SexyTransform2D::RotateDeg(float rot)
{
    RotateRad(3.1415926535897932384626433832795028841971f * rot / 180.0f);
}

void SexyTransform2D::Scale(float sx, float sy)
{
    SexyMatrix3 aMat;
    aMat.LoadIdentity();
    aMat.m00 = sx;
    aMat.m11 = sy;

    *this = aMat * (*this);
}

SexyTransform3D::SexyTransform3D()
{
    LoadIdentity();
}

Transform::Transform() : mMatrix(false)
{
    Reset();
}

void Transform::CalcMatrix() const
{
    if (mNeedCalcMatrix)
    {
        mNeedCalcMatrix = false;

        mMatrix.LoadIdentity();
        mMatrix.m02 = mTransX1;
        mMatrix.m12 = mTransY1;
        mMatrix.m22 = 1;

        if (mHaveScale)
        {
            mMatrix.m00 = mScaleX;
            mMatrix.m11 = mScaleY;
        }
        else if (mHaveRot)
            mMatrix.RotateRad(mRot);

        if (mTransX2!=0 || mTransY2!=0)
            mMatrix.Translate(mTransX2,mTransY2);
    }
}

void Transform::MakeComplex()
{
    if (!mComplex)
    {
        mComplex = true;
        CalcMatrix();
    }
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
    if (!mComplex)
    {
        mNeedCalcMatrix = true;
        if (mHaveRot || mHaveScale)
        {
            mTransX2 += tx;
            mTransY2 += ty;
        }
        else
        {
            mTransX1 += tx;
            mTransY1 += ty;
        }
    }
    else
        mMatrix.Translate(tx,ty);
}

void Transform::RotateRad(float rot)
{
    if (!mComplex)
    {
        if (mHaveScale)
        {
            MakeComplex();
            mMatrix.RotateRad(rot);
        }
        else
        {
            mNeedCalcMatrix = true;
            mHaveRot = true;
            mRot += rot;
        }
    }
    else
        mMatrix.RotateRad(rot);
}

void Transform::RotateDeg(float rot)
{
    RotateRad(3.1415926535897932384626433832795028841971f * rot / 180.0f);
}

void Transform::Scale(float sx, float sy)
{
    if (!mComplex)
    {
        if (mHaveRot || mTransX1!=0 || mTransY1!=0 || (sx<0 && mScaleX*sx!=-1) || sy<0)
        {
            MakeComplex();
            mMatrix.Scale(sx,sy);
        }
        else
        {
            mNeedCalcMatrix = true;
            mHaveScale = true;
            mScaleX *= sx;
            mScaleY *= sy;
        }
    }
    else
        mMatrix.Scale(sx,sy);
}

void Transform::SetMatrix(const SexyTransform2D& theMatrix)
{
    mMatrix = theMatrix;
    mNeedCalcMatrix = false;
    mComplex = true;
}

const SexyTransform2D &Transform::GetMatrix() const
{
    CalcMatrix();
    return mMatrix;
}
