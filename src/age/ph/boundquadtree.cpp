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

// 0x005BE030
phBoundQuadtree::phBoundQuadtree()
{
	Type = QUADTREE;
	Quadtree = 0;
}

// 0x005BE050
bool phBoundQuadtree::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	Quitf("phBoundQuadtree:Load_v110(binary) - not defined yet");
	return false;
}

// 0x005BE070
bool phBoundQuadtree::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	Quitf("phBoundQuadtree:Save_v110(binary) - not defined yet");
	return false;
}

// 0x005BF790
void phBoundQuadtree::LoadTree(datBaseTokenizer &tokenizer, int numCells, int numPolys, int maxHeight, int maxPerCell, float maxDuplication,
	const Vector3 &min, const Vector3 &max)
{
#line 55 "boundquadtree.cpp"
	Quadtree = NEW phPolytree<phQuadtreeCell>;
	Quadtree->Configure(numPolys, maxHeight, maxPerCell, maxDuplication);
	Quadtree->LoadASCII(tokenizer, this, numCells, min, max);
}

// 0x005BF800
bool phBoundQuadtree::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	bool isLoaded = phBoundGeometry::LoadASCII_v110(tokenizer);
	if (!tokenizer.CheckToken("otNumCells:"))
		tokenizer.MatchToken("qtNumCells:");
	int numCells = tokenizer.GetInt();
	if (!tokenizer.CheckToken("otNumPolys:"))
		tokenizer.MatchToken("qtNumPolys:");
	int numPolys = tokenizer.GetInt();
	Vector3 min;
	if (!tokenizer.CheckToken("otBoxMin:"))
		tokenizer.MatchToken("qtBoxMin:");
	tokenizer.GetVector(min);
	Vector3 max;
	if (!tokenizer.CheckToken("otBoxMax:"))
		tokenizer.MatchToken("qtBoxMax:");
	tokenizer.GetVector(max);
	if (!tokenizer.CheckToken("otMaxHeight:"))
		tokenizer.MatchToken("qtMaxHeight:");
	int maxHeight = tokenizer.GetInt();
	if (!tokenizer.CheckToken("otMaxPerCell:"))
		tokenizer.MatchToken("qtMaxPerCell:");
	int maxPerCell = tokenizer.GetInt();
	if (!tokenizer.CheckToken("otMaxDuplication:"))
		tokenizer.MatchToken("qtMaxDuplication:");
	float maxDuplication = tokenizer.GetFloat();
	LoadTree(tokenizer, numCells, numPolys, maxHeight, maxPerCell, maxDuplication, min, max);
	return isLoaded;
}

// 0x005BF970
bool phBoundQuadtree::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	bool isSaved = phBoundGeometry::SaveASCII_v110(tokenizer);
	tokenizer.PutDelimiter("qtNumCells: ");
	tokenizer.Put(Quadtree->CountCells());
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtNumPolys: ");
	tokenizer.Put(Quadtree->NumPolyIndices);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtBoxMin: ");
	tokenizer.Put(Quadtree->Min);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtBoxMax: ");
	tokenizer.Put(Quadtree->Max);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtMaxHeight: ");
	tokenizer.Put(Quadtree->MaxHeight);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtMaxPerCell: ");
	tokenizer.Put(Quadtree->MaxPerCell);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("qtMaxDuplication: ");
	tokenizer.Put(Quadtree->MaxDuplication);
	tokenizer.PutDelimiter("\n");
	Quadtree->SaveASCII(tokenizer);
	return isSaved;
}

// 0x005BFB00
void phBoundQuadtree::FindParts(const Matrix34 &matrix, const Matrix34 &lastMatrix, const phBound *bound, const Matrix34 &treeMatrix,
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
	Quadtree->FindAll(center, radius, box, NumListPolygons, ListPolygons, NumListEdges, ListEdges, NumListVertices, ListVertices, useBox);
}

// 0x005BFF20
bool phBoundQuadtree::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	Quadtree->FindPolys(center, radius, NumListPolygons, ListPolygons);
	return phCollisionPrim::SphereToPolygonal(center, radius, this, position, normal, depth);
}

// 0x005BFF70
bool phBoundQuadtree::TestHotdog(const Vector3 &start, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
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
		Quadtree->FindPolysAndEdges(center, boundRadius, box, NumListPolygons, ListPolygons, NumListEdges, ListEdges);
	else
		Quadtree->FindAll(center, boundRadius, box, NumListPolygons, ListPolygons, NumListEdges, ListEdges, NumListVertices, ListVertices,
			true);
	return phCollisionPrim::HotdogToPolygonal(start, axis, radius, length, this, position, normal, depth, isSweep);
}

// 0x005C06B0
phBoundQuadtree::phBoundQuadtree(datResource &resource) : phBoundTree(resource)
{
	resource.Place(Quadtree);
	new (Quadtree) phPolytree<phQuadtreeCell>(resource);
	Quadtree->Bound = this;
}

// 0x005C0920
bool phBoundQuadtree::TestBoundQuadtreePoly(phImpact *impact, phEdgeIntersection *intersectionsA, int *countA,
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
		TestSmallBound(boundB, localB, lastLocalB, impact->Tolerance, intersectionsB, countB, unknown08);
	} else {
		Warningf("phBoundQuadtree::TestBoundQuadtreePoly - colliding bound is > 30 polygons");
	}
	return *countA + *countB > 0;
}

// 0x005C0AB0
bool phBoundQuadtree::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	return Quadtree->TestSegment(segment, intersection, maxDistance) ? true : false;
}

// 0x005C0AE0
bool phBoundQuadtree::TestSegments(phSegmentGroup &group) const
{
	return Quadtree->TestSegments(group) ? true : false;
}

// 0x005C0B00
phBoundQuadtree::~phBoundQuadtree()
{
	delete Quadtree;
}

// 0x005C0B30
bool phBoundQuadtree::TestImpactGeometry(phImpact *impact)
{
	bool isHit = false;
	int countA = 0;
	int countB = 0;
	if (TestBoundQuadtreePoly(impact, IntersectionsA, &countA, IntersectionsB, &countB)) {
		Vector3 offset(impact->MatrixB->d);
		offset.Subtract(impact->MatrixA->d);
		isHit = FindImpactsPolyToPoly(impact, offset, countA, countB);
	}
	return isHit;
}
