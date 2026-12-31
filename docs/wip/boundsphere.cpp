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

// 10 variants. Differs only in the order of terms: UnTransform3x3 of end, the dot product (retail loads normal first) and the x row of the last Transform3x3.
// 0x005A1450
bool phBoundSphere::TestImpactSphere(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	Vector3 center(matrixB.d);
	center.Subtract(matrixA.d);
	Vector3 movement;
	FUN_0060f2b0(matrixA, impact->LastMatrixA, impact->LastMatrixB, center, movement);
	const phBound *boundB = impact->BoundB;
	if (boundB->IsOffset)
		center.Add(boundB->Offset);
	Vector3 end;
	matrixA.UnTransform3x3(center, end);
	Vector3 position(ORIGIN), normal(ORIGIN);
	Vector3 start;
	start.Subtract(end, movement);
	float radius = boundB->GetRadius();
	float depth = 0.0f;
	float length2 = movement.Mag2();
	Vector3 positionB;
	bool isHit;
	if (length2 > 1e-6f && TestHotdog(start, movement, radius, sqrtf(length2), position, normal, depth, true)) {
		isHit = true;
		movement.Normalize();
		positionB.AddScaled(position, movement, depth);
		depth = -(normal.Dot(movement) * depth);
	} else if (TestSphere(end, radius, position, normal, depth)) {
		isHit = true;
		positionB.SubtractScaled(position, normal, depth);
	} else {
		isHit = false;
	}
	if (!isHit)
		return false;
	center.Set(position);
	if (IsOffset)
		center.Subtract(Offset);
	normal.Negate();
	matrixA.Transform(position);
	matrixA.Transform(positionB);
	matrixA.Transform3x3(normal);
	impact->AddContact(position, positionB, normal, depth, 0, 0, 0);
	return true;
}
