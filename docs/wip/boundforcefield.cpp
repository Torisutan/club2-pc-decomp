// Not exact yet, from src/age/ph/boundforcefield.cpp.
#include "ph/boundforcefield.h"

// Differs in the order of two terms of a dot product and where a value leaves the FPU stack (6 variants). phBoundSphere has the
// same function.
// The exe uses this function for phBoundSphere too.
// 0x005A2400
bool phBoundForceField::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	Vector3 v(point);
	if (IsOffset)
		v.Subtract(Offset);
	float distance2 = v.Mag2();
	if (distance2 > Radius * Radius)
		return false;
	if (intersection) {
		float distance = sqrtf(distance2);
		Vector3 normal;
		normal.Scale(v, 1.0f / distance);
		intersection->Set(point, normal, 0.0f, Radius - distance, 0, false, 0);
	}
	return true;
}

// Retail sets Active before the vtable pointer (7 variants).
// 0x005A3540
phBoundForceField::phBoundForceField() : Active(false)
{
	Type = FORCESPHERE;
	Init();
	NumMaterials = 0;
	HasDirection = false;
	ForceType = 0;
	MinForceRadius = 1.0f;
}

// Differs only in the order of two terms of the length: written in place as x * x + z * z + y * y it is exact, through Mag2 not
// (28 forms of Mag2 tried).
// 0x005A24E0
bool phBoundForceField::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	if (Active) {
		phSegment local;
		local.StartPos.Subtract(segment->StartPos, Position);
		local.EndPos.Subtract(segment->EndPos, Position);
		float radius2 = Radius * Radius;
		if (local.StartPos.Mag2() < radius2)
			return false;
		Vector3 direction;
		direction.Subtract(local.EndPos, local.StartPos);
		float t1, t2;
		if (!SegmentToSphereIntersections(local.StartPos, direction, radius2, &t1, &t2) || t1 > maxDistance)
			return false;
		if (!intersection)
			return true;
		if (segment->Flag == 3)
			return true;
		Vector3 normal, position;
		normal.Scale(direction, t1);
		normal.Add(local.StartPos);
		position.Lerp(t1, local.StartPos, local.EndPos);
		intersection->Set(position, normal, t1, 0.0f, 0, true, 0);
		return true;
	}
	return false;
}
