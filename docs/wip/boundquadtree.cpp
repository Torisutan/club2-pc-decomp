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
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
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

// 0x005BE090, 10 variants, the right size (3,728 bytes, 1,262 instructions; 44 lines differ, all of them only other scratch registers):
// it belongs after 0x005BE070 and needs vector/vector4.h and malloc.h. Retail loads the pointer to the corner again after
// BackupDispByPenetration, ours keeps it in edx.
// What was found for an edge of the small bound. Our names.
struct phEdgeHit {
	unsigned short InPolygon;            // 0xffff if there is none
	unsigned short OutPolygon;
	float InDistance;
	float OutDistance;
	float InDepth;
	float OutDepth;
};

// The same for a corner on its way from the last frame.
struct phCornerHit {
	unsigned short Polygon;
	float Distance;
	float Depth;
	Vector3 Start;
};

inline int HasOppositeSign(const float &a, const float &b) { return (*(const int *)&a ^ *(const int *)&b) & 0x80000000; }

void BackupDispByPenetration(Vector3 &start, const Vector3 &end, float penetration);

// 0x005BE090
void phBoundQuadtree::TestSmallBound(const phBoundPolygonal *bound, const Matrix34 &matrix, const Matrix34 &lastMatrix, float margin,
	phEdgeIntersection *intersections, int *count, bool useLast) const
{
	int numVertices = bound->NumVertices;
	phEdgeHit *edgeHits = (phEdgeHit *)_alloca(bound->NumEdges * sizeof(phEdgeHit));
	int numPoints = (numVertices + 3) & ~3;
	float *dots = (float *)_alloca(numPoints * sizeof(float));
	Vector4 *points = (Vector4 *)_alloca(numPoints * sizeof(Vector4));
	int numCorners;
	phCornerHit *cornerHits;
	if (useLast) {
		numCorners = numVertices;
		cornerHits = (phCornerHit *)_alloca(numVertices * sizeof(phCornerHit));
	} else {
		numCorners = 0;
		cornerHits = 0;
	}
	int i;
	for (i = bound->NumEdges - 1; i >= 0; i--) {
		edgeHits[i].InPolygon = 0xffff;
		edgeHits[i].OutPolygon = 0xffff;
		edgeHits[i].InDistance = 2.0f;
		edgeHits[i].OutDistance = -1.0f;
	}
	matrix.Transform4(bound->Vertices, points, numPoints);
	for (i = numCorners - 1; i >= 0; i--) {
		cornerHits[i].Polygon = 0xffff;
		cornerHits[i].Distance = 2.0f;
		lastMatrix.Transform(bound->Vertices[i], cornerHits[i].Start);
	}

	int j;
	for (j = NumListPolygons - 1; j >= 0; j--) {
		int index = ListPolygons[j];
		const phPolygon &polygon = Polygons[index];
		Vector4 corner;
		corner.Set(Vertices[polygon.GetVertexIndex(0)], 0.0f);
		Vector4 normal;
		normal.Set(polygon.Normal, 0.0f);
		i = numVertices - 1;
		do {
			Vector3 offset;
			offset.Subtract((const Vector3 &)points[i], (const Vector3 &)corner);
			dots[i] = offset.Dot((const Vector3 &)normal);
			i--;
		} while (i >= 0);
		for (i = numCorners - 1; i >= 0; i--) {
			if (dots[i] < 0.0f) {
				phCornerHit &hit = cornerHits[i];
				Vector3 offset;
				offset.Subtract(hit.Start, (const Vector3 &)corner);
				float dot = offset.Dot((const Vector3 &)normal);
				if (!(dot > 0.0f)) {
					if (dot <= margin * -1.5f)
						continue;
					BackupDispByPenetration(hit.Start, (const Vector3 &)points[i], margin);
					offset.Subtract(hit.Start, (const Vector3 &)corner);
					dot = offset.Dot((const Vector3 &)normal);
				}
				if (dot > 0.0f) {
					float t = dot / (dot - dots[i]);
					if (t < hit.Distance && polygon.DetectSegmentDirected(Vertices, hit.Start, (const Vector3 &)points[i])) {
						hit.Distance = t;
						hit.Polygon = index;
						hit.Depth = -dots[i];
					}
				}
			}
		}
		for (i = bound->NumEdges - 1; i >= 0; i--) {
			int vertex1 = bound->Edges[i].Vertex1;
			int vertex2 = bound->Edges[i].Vertex2;
			if (HasOppositeSign(dots[vertex2], dots[vertex1])) {
				phEdgeHit &hit = edgeHits[i];
				float t = dots[vertex1] / (dots[vertex1] - dots[vertex2]);
				if ((t > hit.OutDistance || t < hit.InDistance)
					&& polygon.DetectSegmentUndirected(Vertices, (const Vector3 &)points[vertex1], (const Vector3 &)points[vertex2])) {
					if (t <= hit.InDistance && (dots[vertex1] > 0.0f || t < hit.InDistance)) {
						hit.InPolygon = index;
						hit.InDistance = t;
						if (dots[vertex1] >= 0.0f)
							hit.InDepth = -dots[vertex2];
						else
							hit.InDepth = dots[vertex1];
					}
					if (t >= hit.OutDistance && (dots[vertex1] < 0.0f || t > hit.OutDistance)) {
						hit.OutPolygon = index;
						hit.OutDistance = t;
						if (dots[vertex1] >= 0.0f)
							hit.OutDepth = -dots[vertex2];
						else
							hit.OutDepth = dots[vertex1];
					}
				}
			}
		}
	}

	int numHits = 0;
	for (i = 0; i < numCorners; i++) {
		if (cornerHits[i].Polygon != 0xffff) {
			numHits++;
			intersections->Distance = cornerHits[i].Distance;
			intersections->Depth = cornerHits[i].Depth;
			intersections->IsFront = true;
			intersections->StartPos.Set(cornerHits[i].Start);
			intersections->EndPos.Set((const Vector3 &)points[i]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = this;
			intersections->Index = cornerHits[i].Polygon;
			intersections->Polygon = &Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = i;
			intersections->EdgeBound = bound;
			intersections->IsVertex = true;
			intersections->IsInterior = false;
			intersections->Vertex1 = -1;
			intersections->Vertex2 = i;
			intersections++;
		}
	}
	for (i = 0; i < bound->NumEdges; i++) {
		const phEdgeHit &hit = edgeHits[i];
		if (hit.InPolygon != 0xffff) {
			numHits++;
			intersections->Distance = hit.InDistance;
			if (hit.InDepth <= 0.0f) {
				intersections->Depth = -hit.InDepth;
				intersections->IsFront = false;
			} else {
				intersections->Depth = hit.InDepth;
				intersections->IsFront = true;
			}
			const phPolyPair &pair = bound->Edges[i];
			intersections->StartPos.Set((const Vector3 &)points[pair.Vertex1]);
			intersections->EndPos.Set((const Vector3 &)points[pair.Vertex2]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = this;
			intersections->Index = hit.InPolygon;
			intersections->Polygon = &Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = i;
			intersections->EdgeBound = bound;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = pair.Vertex1;
			intersections->Vertex2 = pair.Vertex2;
			intersections->EdgeNormal = bound->GetEdgeNormal(i);
			intersections->EdgeNormal.Dot3x3(matrix);
			intersections++;
		}
		if (hit.OutPolygon != 0xffff && hit.OutPolygon != hit.InPolygon) {
			numHits++;
			intersections->Distance = hit.OutDistance;
			if (hit.OutDepth <= 0.0f) {
				intersections->Depth = -hit.OutDepth;
				intersections->IsFront = false;
			} else {
				intersections->Depth = hit.OutDepth;
				intersections->IsFront = true;
			}
			const phPolyPair &pair = bound->Edges[i];
			intersections->StartPos.Set((const Vector3 &)points[pair.Vertex1]);
			intersections->EndPos.Set((const Vector3 &)points[pair.Vertex2]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = this;
			intersections->Index = hit.OutPolygon;
			intersections->Polygon = &Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = i;
			intersections->EdgeBound = bound;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = pair.Vertex1;
			intersections->Vertex2 = pair.Vertex2;
			intersections->EdgeNormal = bound->GetEdgeNormal(i);
			intersections->EdgeNormal.Dot3x3(matrix);
			intersections++;
		}
	}
	*count = numHits;
}
