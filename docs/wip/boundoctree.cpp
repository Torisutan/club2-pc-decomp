// Not exact yet, from src/age/ph/boundoctree.cpp.
#include "ph/boundoctree.h"
#include "ph/impact.h"
#include "ph/polytree.h"

// 0x005C2FE0: 10 variants. Order of the operands of center and of the loads for box.d, which has no use.
bool phBoundOctree::TestImpactHotdog(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	const phBoundHotdog *boundB = (const phBoundHotdog *)impact->BoundB;
	const Matrix34 &lastMatrixB = impact->LastMatrixB;
	Vector3 offset;
	offset.Subtract(matrixB.d, matrixA.d);
	if (boundB->IsOffset) {
		Vector3 worldOffset;
		matrixB.Transform3x3(boundB->Offset, worldOffset);
		offset.Add(worldOffset);
	}
	Vector3 center;
	matrixA.UnTransform3x3(offset, center);
	Matrix34 box(matrixB);
	box.Dot3x3Transpose(matrixA);
	float radius = boundB->GetHotdogRadius();
	box.d.Set(boundB->HotdogRadius, boundB->Length * 0.5f + radius, boundB->HotdogRadius);
	FindParts(matrixB, lastMatrixB, boundB, matrixA, center);
	if (!NumListPolygons)
		return false;
	return phBoundPolygonal::TestImpactHotdog(impact);
}

// Exact, but only with the unused local radius: something else that the original had is missing.
// 0x005C2ED0
bool phBoundOctree::TestImpactSphere(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	const phBound *boundB = impact->BoundB;
	const Matrix34 &lastMatrixB = impact->LastMatrixB;
	Vector3 offset;
	offset.Subtract(matrixB.d, matrixA.d);
	if (boundB->IsOffset) {
		Vector3 worldOffset;
		matrixB.Transform3x3(boundB->Offset, worldOffset);
		offset.Add(worldOffset);
	}
	Vector3 center;
	matrixA.UnTransform3x3(offset, center);
	float radius = boundB->Radius;
	FindParts(matrixB, lastMatrixB, boundB, matrixA, center);
	if (!NumListPolygons)
		return false;
	return phBoundPolygonal::TestImpactSphere(impact);
}
