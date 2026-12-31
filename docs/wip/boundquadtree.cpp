// Not exact yet, from src/age/ph/boundquadtree.cpp.
#include "ph/boundoctree.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/polygon.h"
#include "ph/polytree.h"

// 0x005BFCD0: 10 variants. The products of the x of StartPos are in another order (y, z, x in the original). The unused radius put that of
// EndPos right, and center is not used either: other code that does nothing is probably missing.
void phBoundTree::TestListEdges(const phBoundPolygonal *bound, const Matrix34 &boundMatrix, const Vector3 &center, const Matrix34 &matrix,
	phEdgeIntersection *intersections, int *count) const
{
	int room = MaxIntersections;
	float radius = bound->Radius;
	Matrix34 local;
	local.DotTranspose(matrix, boundMatrix);
	for (int i = 0; i < NumListEdges; i++) {
		int index = ListEdges[i];
		const phPolyPair &edge = Edges[index];
		const Vector3 &start = Vertices[edge.Vertex1];
		const Vector3 &end = Vertices[edge.Vertex2];
		phSegment segment;
		segment.StartPos.Dot(start, local);
		segment.EndPos.Dot(end, local);
		int numHits = bound->FindIntersections(&segment, intersections, room > 1 ? intersections + 1 : 0);
		room -= numHits;
		for (int j = numHits; j; j--, intersections++) {
			intersections->StartPos.Set(segment.StartPos);
			intersections->EndPos.Set(segment.EndPos);
			intersections->PolygonBound = bound;
			intersections->Polygon = &bound->Polygons[intersections->Index];
			intersections->Edge = index;
			intersections->EdgeBound = this;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = edge.Vertex1;
			intersections->Vertex2 = edge.Vertex2;
			intersections->EdgeNormal = GetEdgeNormal(index, intersections->EdgeNormal);
		}
	}
	*count = MaxIntersections - room;
}

// 0x005C0700: 13 variants, over the limit. The products of worldOffset.y and z are in another order. TestImpactHotdog has the same code and
// is exact with an unused "float radius = boundB->Radius;" before FindParts, as is the function for octrees. Not tried here any more.
bool phBoundQuadtree::TestImpactSphere(phImpact *impact)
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
	FindParts(matrixB, lastMatrixB, boundB, matrixA, center);
	if (!NumListPolygons)
		return false;
	return phBoundPolygonal::TestImpactSphere(impact);
}

// Exact, but only with the unused local radius: something else that the original had is missing.
// 0x005C0810
bool phBoundQuadtree::TestImpactHotdog(phImpact *impact)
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
	return phBoundPolygonal::TestImpactHotdog(impact);
}
