// Name: ComputePlane in OpenMM2, code/midtown2/vector7/vector4.h (GPL-3.0).
#include "vector/vector4.h"
#include "vector/vector3.h"

// 0x00611C20
void Vector4::ComputePlane(const Vector3 &point, const Vector3 &normal)
{
	x = normal.x;
	y = normal.y;
	z = normal.z;
	w = 0.0f;
	w = x * point.x + y * point.y + z * point.z;
}
