#include "SexyVector.h"

#include "SexyCoords.h"

using namespace Sexy;

SexyVector3 SexyVector3::Enter(const SexyAxes3& inAxes) const
{
	return SexyVector3(Dot(inAxes.vX), Dot(inAxes.vY), Dot(inAxes.vZ));
}

SexyVector3 SexyVector3::Enter(const SexyCoords3 &inCoords)
{
	return (*this - inCoords.t).Enter(inCoords.r) / inCoords.s;
}

SexyVector3 SexyVector3::Leave(const SexyCoords3 &inCoords)
{
	SexyVector3 aScaled(inCoords.s.x * x, inCoords.s.y * y, inCoords.s.z * z);
	return inCoords.t + aScaled.Leave(inCoords.r);
}

SexyVector3 SexyVector3::Leave(const SexyAxes3& inAxes)
{
	return inAxes.vX * x + inAxes.vY * y + inAxes.vZ * z;
}

bool SexyVector3::ApproxEquals(const SexyVector3 &inV, float inTol)
{
	return (fabsf(inV.x - x) <= inTol) &&
		   (fabsf(inV.y - y) <= inTol) &&
		   (fabsf(inV.z - z) <= inTol);
}

SexyVertex2D::SexyVertex2D()
{
	z = 0.0f;
	rhw = 1.0f;
	color = 0;
	specular = 0;
}

SexyVertex2D::SexyVertex2D(float x, float y, float u, float v) :
	x(x), y(y), u(u), v(v)
{
	z = 0.0f;
	rhw = 1.0f;
	specular = 0;
}

SexyVertex2D::SexyVertex2D(float x, float y, float u, float v, uint color) :
	x(x), y(y), u(u), v(v), color(color)
{
	z = 0.0f;
	rhw = 1.0f;
	specular = 0;
}
