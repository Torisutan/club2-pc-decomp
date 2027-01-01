// Not exact yet, from src/age/ph/boundsphere.cpp.
#include "ph/boundsphere.h"

// 10 variants. Differs only in the order of terms: UnTransform3x3 of end, the dot product (retail loads normal first) and the x row of the last Transform3x3.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 8: DotProduct for the depth leaves 14 lines: the y and x products of UnTransform3x3 of end, and the x row of the last Transform3x3.
// All other bodies of UnTransform3x3 give the same.
// Round 9: 5 variants: none below 12 lines.
// Round 11 (4 variants): one function for the three transforms at the end (any order of parameters, Dot and Dot3x3): far worse.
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
		depth = -(normal.DotProduct(movement) * depth);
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
