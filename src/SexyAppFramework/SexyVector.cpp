#include "SexyVector.h"

using namespace Sexy;

SexyVertex2D::SexyVertex2D()
{
	z = 0.0f;
	rhw = 1.0f;
	color = 0;
	specular = 0;
}

SexyVertex2D::SexyVertex2D(float x, float y, float u, float v, uint color) :
	x(x), y(y), u(u), v(v), color(color)
{
	z = 0.0f;
	rhw = 1.0f;
	specular = 0;
}
