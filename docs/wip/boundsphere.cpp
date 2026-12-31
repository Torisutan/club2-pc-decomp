// Not exact yet, from src/age/ph/boundsphere.cpp.
#include "ph/boundsphere.h"

// Differs in the order of two terms of the dot product (11 variants).
// 0x005A1400
float phBoundSphere::GetExtent(const Vector3 &direction) const
{
	Vector3 v(direction);
	v.Normalize();
	return Offset.Dot(v) + Radius;
}

// Differs in where the vtable pointer is set and in one register; with a cast instead of PlaceReference only in the register (9
// variants).
// 0x005A0F60
phBoundSphere::phBoundSphere(datResource &resource) : phBound(resource)
{
	resource.PlaceReference(Material, MAKE_MAGIC('P', 'M', 'T', '0'));
}

// Order of the terms of the length as in phBoundForceField::TestSegment, and one value stays on the FPU stack too long (2
// variants).
// 0x005A1C30
bool phBoundSphere::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	Vector3 v(center);
	if (IsOffset)
		v.Subtract(Offset);
	float distance2 = v.Mag2();
	float totalRadius = Radius + radius;
	if (totalRadius * totalRadius > distance2) {
		float distance;
		if (distance2 > 1e-12f) {
			distance = sqrtf(distance2);
			normal.Scale(v, 1.0f / distance);
		} else {
			distance = 0.0f;
			normal.Set(0.0f, 1.0f, 0.0f);
		}
		depth = Radius + radius - distance;
		position.SubtractScaled(center, normal, radius - depth);
		return true;
	}
	return false;
}
