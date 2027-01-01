// The file name is from the exe. The tree itself is in ph/polytree.h, names: see boundoctree.h.
#include "ph/boundoctree.h"
#include "core/output.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/collisionprim.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/polygon.h"
#include "ph/phmath.h"
#include "ph/polytree.h"

// 0x005C0C00
phBoundOctree::phBoundOctree()
{
	Type = OCTREE;
	Octree = 0;
}

// 0x005C0C20
bool phBoundOctree::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	Quitf("phBoundOctree:Load_v110(binary) - not defined yet");
	return false;
}

// 0x005C0C40
bool phBoundOctree::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	Quitf("phBoundOctree:Save_v110(binary) - not defined yet");
	return false;
}

// 0x005C2280
void phBoundOctree::LoadTree(datBaseTokenizer &tokenizer, int numCells, int numPolys, int maxHeight, int maxPerCell, float maxDuplication,
	const Vector3 &min, const Vector3 &max)
{
#line 55 "boundoctree.cpp"
	Octree = NEW phPolytree<phOctreeCell>;
	Octree->Configure(numPolys, maxHeight, maxPerCell, maxDuplication);
	Octree->LoadASCII(tokenizer, this, numCells, min, max);
}

// 0x005C22F0
bool phBoundOctree::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	bool isLoaded = phBoundGeometry::LoadASCII_v110(tokenizer);
	tokenizer.MatchToken("otNumCells:");
	int numCells = tokenizer.GetInt();
	tokenizer.MatchToken("otNumPolys:");
	int numPolys = tokenizer.GetInt();
	Vector3 min;
	tokenizer.MatchToken("otBoxMin:");
	tokenizer.GetVector(min);
	Vector3 max;
	tokenizer.MatchToken("otBoxMax:");
	tokenizer.GetVector(max);
	tokenizer.MatchToken("otMaxHeight:");
	int maxHeight = tokenizer.GetInt();
	tokenizer.MatchToken("otMaxPerCell:");
	int maxPerCell = tokenizer.GetInt();
	tokenizer.MatchToken("otMaxDuplication:");
	float maxDuplication = tokenizer.GetFloat();
	LoadTree(tokenizer, numCells, numPolys, maxHeight, maxPerCell, maxDuplication, min, max);
	return isLoaded;
}

// 0x005C23E0
bool phBoundOctree::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	bool isSaved = phBoundGeometry::SaveASCII_v110(tokenizer);
	tokenizer.PutDelimiter("otNumCells: ");
	tokenizer.Put(Octree->CountCells());
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("otNumPolys: ");
	tokenizer.Put(Octree->NumPolyIndices);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("otBoxMin: ");
	tokenizer.Put(Octree->Min);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("otBoxMax: ");
	tokenizer.Put(Octree->Max);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("otMaxHeight: ");
	tokenizer.Put(Octree->MaxHeight);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("otMaxPerCell: ");
	tokenizer.Put(Octree->MaxPerCell);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("otMaxDuplication: ");
	tokenizer.Put(Octree->MaxDuplication);
	tokenizer.PutDelimiter("\n");
	Octree->SaveASCII(tokenizer);
	return isSaved;
}

// 0x005C2570
void phBoundOctree::FindParts(const Matrix34 &matrix, const Matrix34 &lastMatrix, const phBound *bound, const Matrix34 &treeMatrix,
	const Vector3 &center)
{
	Matrix34 box(matrix);
	box.Dot3x3Transpose(treeMatrix);
	float radius = bound->Radius;
	box.d.Subtract(bound->Max, bound->Min);
	box.d.Scale(0.5f);
	bool useBox = true;
	Vector3 movement(matrix.d);
	movement.Subtract(lastMatrix.d);
	float length2 = movement.Mag2();
	if (length2 > 1e-6f) {
		if (fabsf(movement.Dot(matrix.a)) > box.d.x || fabsf(movement.Dot(matrix.b)) > box.d.y || fabsf(movement.Dot(matrix.c)) > box.d.z)
			useBox = false;
		radius += sqrtf(length2);
	}
	Octree->FindAll(center, radius, box, NumListPolygons, ListPolygons, NumListEdges, ListEdges, NumListVertices, ListVertices, useBox);
}

// 0x005C2740
bool phBoundOctree::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	Octree->FindPolys(center, radius, NumListPolygons, ListPolygons);
	return phCollisionPrim::SphereToPolygonal(center, radius, this, position, normal, depth);
}

// 0x005C2790
bool phBoundOctree::TestHotdog(const Vector3 &start, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
	float &depth, bool isSweep) const
{
	float boundRadius = length * 0.5f + radius;
	Vector3 end;
	end.Add(start, axis);
	Matrix34 box;
	Vector3 center;
	float boxLength;
	FUN_005ce950(start, end, box, center, &boxLength);
	center.Set(box.d);
	box.d.Set(radius, boundRadius, radius);
	if (!isSweep)
		Octree->FindPolysAndEdges(center, boundRadius, box, NumListPolygons, ListPolygons, NumListEdges, ListEdges);
	else
		Octree->FindAll(center, boundRadius, box, NumListPolygons, ListPolygons, NumListEdges, ListEdges, NumListVertices, ListVertices,
			true);
	return phCollisionPrim::HotdogToPolygonal(start, axis, radius, length, this, position, normal, depth, isSweep);
}

// 0x005C3360
phBoundOctree::phBoundOctree(datResource &resource) : phBoundTree(resource)
{
	resource.Place(Octree);
	new (Octree) phPolytree<phOctreeCell>(resource);
	Octree->Bound = this;
}

// 0x005C3180
bool phBoundOctree::TestBoundTerrainPoly(phImpact *impact, phEdgeIntersection *intersectionsA, int *countA,
	phEdgeIntersection *intersectionsB, int *countB)
{
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &matrixA = *impact->MatrixA;
	const phBoundPolygonal *boundB = (const phBoundPolygonal *)impact->BoundB;
	bool unknown08 = impact->Unknown08;
	const Matrix34 &lastMatrixB = impact->LastMatrixB;
	Vector3 worldOffset;
	boundB->GetWorldOffset(matrixB, worldOffset);
	Vector3 offset;
	offset.Subtract(worldOffset, matrixA.d);
	Vector3 center;
	matrixA.UnTransform3x3(offset, center);
	FindParts(matrixB, lastMatrixB, boundB, matrixA, center);
	if (!NumListPolygons)
		return false;
	TestListEdges(boundB, matrixB, center, matrixA, intersectionsA, countA);
	if (boundB->NumVertices <= 30) {
		Matrix34 localB(matrixB);
		localB.DotTranspose(matrixA);
		Matrix34 lastLocalB(lastMatrixB);
		lastLocalB.DotTranspose(matrixA);
		TestSmallBound(boundB, localB, lastLocalB, impact->Tolerance, unknown08, intersectionsB, countB);
	} else {
		Warningf("phBoundOctree::TestBoundTerrainPoly - colliding bound is > 30 polygons");
	}
	return *countA + *countB > 0;
}

// 0x005C3310
bool phBoundOctree::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	return Octree->TestSegment(segment, intersection, maxDistance) ? true : false;
}

// 0x005C3340
bool phBoundOctree::TestSegments(phSegmentGroup &group) const
{
	return Octree->TestSegments(group) ? true : false;
}

// 0x005C33B0
phBoundOctree::~phBoundOctree()
{
	delete Octree;
}

// 0x005C33E0
bool phBoundOctree::TestImpactGeometry(phImpact *impact)
{
	bool isHit = false;
	int countA = 0;
	int countB = 0;
	if (TestBoundTerrainPoly(impact, IntersectionsA, &countA, IntersectionsB, &countB)) {
		Vector3 offset(impact->MatrixB->d);
		offset.Subtract(impact->MatrixA->d);
		isHit = FindImpactsPolyToPoly(impact, offset, countA, countB);
	}
	return isHit;
}
