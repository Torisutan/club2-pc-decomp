// Not exact yet, from src/age/ph/boundterrainoctree.cpp.

// 0x005C4890: only the order of the three squares differs (retail y, z, x). 14 variants, so leave it.
bool phBoundTerrainOctree::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	bool isHit = false;
	Vector3 delta;
	delta.Subtract(center, Offset);
	float reach = radius + Radius;
	if (delta.Mag2() <= reach * reach) {
		ClearPolyBits();
		BitState = 1;
		depth = 0.0f;
		if (Root->IsInside(center) || Root->IsTouched(center, radius))
			isHit = TestCellSphere(Root, center, radius, position, normal, depth);
	}
	return isHit;
}

// 0x005CA760: only the copy of matrixB.d differs, retail loads and stores z first.
bool phBoundTerrain::TestBoundTerrainPoly(phImpact *impact, phEdgeIntersection *intersectionsA, int *countA,
	phEdgeIntersection *intersectionsB, int *countB)
{
	const phBoundPolygonal *boundB = (const phBoundPolygonal *)impact->BoundB;
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &lastMatrixB = impact->LastMatrixB;
	bool unknown08 = impact->Unknown08;
	TestEdges(boundB, matrixB, intersectionsA, countA);
	Vector3 position;	// not set in the first case
	if (boundB->NumVertices <= 30) {
		TestSmallBound(boundB, matrixB, lastMatrixB, impact->Tolerance, intersectionsB, countB, position, unknown08);
	} else {
		position.Set(matrixB.d);
		boundB->TestBoundPolyPolyUseDot(this, &matrixB, &lastMatrixB, impact->MatrixA, &impact->LastMatrixA, impact->Tolerance,
			intersectionsB, countB, -FLT_MAX, &position, unknown08);
	}
	return *countA + *countB > 0;
}

// 0x005CD770: retail returns the int as it is, but the callers test only al.
bool phTerrainCell::IsTouched(const Vector3 &center, float radius) const
{
	return FUN_0060f100(center, radius, Min, Max, M34_IDENTITY, 0);
}
