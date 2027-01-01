// The file name is ours.
#include "ph/boundterrain.h"
#include "ph/collisionprim.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/polygon.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include <float.h>
#include <string.h>

// 0x005C5500
phBoundTerrain6::phBoundTerrain6()
{
	Type = TERRAIN6;
}

// The edges of this bound against the polygons of the other. It was never written.
// 0x005C5530
int phBoundTerrain6::TestEdges(const phBoundPolygonal *other, const Matrix34 &matrix, const Matrix34 &otherMatrix,
	phEdgeIntersection *intersections, int *count) const
{
	if (!Unknown8C)
		*count = 0;
	return 0;
}

// 0x005C5560
bool phBoundTerrain6::TestBoundTerrainPoly(phImpact *impact, phEdgeIntersection *intersectionsA, int *countA,
	phEdgeIntersection *intersectionsB, int *countB)
{
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &matrixA = *impact->MatrixA;
	const phBoundPolygonal *boundB = (const phBoundPolygonal *)impact->BoundB;
	Vector3 offset(matrixB.d);
	offset.Subtract(matrixA.d);
	bool unknown08 = impact->Unknown08;
	TestEdges(boundB, matrixA, matrixB, intersectionsA, countA);
	boundB->TestBoundPolyPolyUseDot(this, &matrixB, &impact->LastMatrixB, &matrixA, &impact->LastMatrixA, impact->Tolerance,
		intersectionsB, countB, -FLT_MAX, &offset, unknown08);
	return *countA + *countB > 0;
}

// 0x005C6610
bool phBoundTerrain6::TestImpactGeometry(phImpact *impact)
{
	int countA = 0;
	int countB = 0;
	if (TestBoundTerrainPoly(impact, IntersectionsA, &countA, IntersectionsB, &countB)) {
		Vector3 offset(impact->MatrixB->d);
		offset.Subtract(impact->MatrixA->d);
		return FindImpactsPolyToPoly(impact, offset, countA, countB);
	}
	return false;
}

// 0x005C66C0
int phBoundTerrain::FindCell(float x, float z, int *column, int *row) const
{
	*row = (int)((z - Min.z) * InvCellSize.z);
	*column = (int)((x - Min.x) * InvCellSize.x);
	*row = Clamp(*row, 0, NumRows - 1);
	*column = Clamp(*column, 0, NumColumns - 1);
	return *row * NumColumns + *column;
}

// 0x005C6750
phBoundTerrain::phBoundTerrain()
{
	Unknown8C = false;
	NumRows = 0;
	UnknownA0 = 0;
	NumColumns = 0;
	UnknownB0 = 0;
	UnknownB4 = 0;
	UnknownB8 = 0;
	PolyBits = 0;
	EdgeBits = 0;
	Type = TERRAIN;
	BitState = 2;
	InvCellSize.Set(1.0f, 1.0f, 1.0f);
	Cells = 0;
}

// 0x005C67D0
phBoundTerrain::~phBoundTerrain()
{
	delete[] UnknownB0;
	delete[] UnknownB4;
	delete[] UnknownB8;
	delete[] PolyBits;
	delete[] EdgeBits;
	delete[] Cells;
}

// 0x005C6830
void phBoundTerrain::ClearPolyBits() const
{
	if (BitState) {
		memset(PolyBits, 0, (NumPolygons + 7) >> 3);
		BitState = 0;
	}
}

// 0x005C75B0
void phBoundTerrain::FindCells(const phSegment *segment) const
{
	ClearPolyBits();
	BitState = 1;
	int column, row;
	if (segment->StartPos.x == segment->EndPos.x && segment->StartPos.z == segment->EndPos.z) {
		if (segment->StartPos.x < Min.x || segment->StartPos.x > Max.x || segment->StartPos.z < Min.z || segment->StartPos.z > Max.z) {
			NumCells = 0;
			BitState = 0;
			return;
		}
		int cell = FindCell(segment->StartPos.x, segment->StartPos.z, &column, &row);
		if (UnknownB4[cell] == 0) {
			NumCells = 0;
			return;
		}
		NumCells = 1;
		Cells[0] = cell;
		return;
	}
	if ((segment->StartPos.x < Min.x && segment->EndPos.x < Min.x) || (segment->StartPos.x > Max.x && segment->EndPos.x > Max.x) ||
		(segment->StartPos.y < Min.y && segment->EndPos.y < Min.y) || (segment->StartPos.y > Max.y && segment->EndPos.y > Max.y) ||
		(segment->StartPos.z < Min.z && segment->EndPos.z < Min.z) || (segment->StartPos.z > Max.z && segment->EndPos.z > Max.z)) {
		NumCells = 0;
		BitState = 0;
		return;
	}
	int first = FindCell(segment->StartPos.x, segment->StartPos.z, &column, &row);
	int last = FindCell(segment->EndPos.x, segment->EndPos.z, &column, &row);
	if (first == last) {
		if (UnknownB4[first] == 0) {
			NumCells = 0;
			return;
		}
		NumCells = 1;
		Cells[0] = first;
		return;
	}
	FindCells(segment->StartPos.x, segment->StartPos.z, segment->EndPos.x, segment->EndPos.z);
}

// 0x005C77C0
bool phBoundTerrain::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	bool isHit = false;
	if (intersection && segment->Flag != 2) {
		intersection->Distance = maxDistance;
		FindCells(segment);
		for (int i = 0; i < NumCells; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (int j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
				int poly = *polys++;
				if (!TestAndSetPolyBit(poly) &&
					Polygons[poly].TestSegmentDirected(Vertices, *segment, intersection, intersection->Distance)) {
					isHit = true;
					intersection->Index = poly;
				}
			}
		}
		if (isHit)
			return true;
	} else {
		phIntersection unused;
		FindCells(segment);
		for (int i = 0; i < NumCells; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (int j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
				int poly = *polys++;
				if (!TestAndSetPolyBit(poly) && Polygons[poly].TestSegmentDirected(Vertices, *segment, &unused, maxDistance))
					return true;
			}
		}
	}
	return false;
}

// 0x005C79B0
int phBoundTerrain::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	float inDistance = 2.0f;
	float outDistance = -1.0f;
	int count = 0;
	int i, j;
	phIntersection intersection;
	phIntersection unused;
	if (in && segment->Flag != 2) {
		FindCells(segment);
		for (i = 0; i < NumCells; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
				int poly = *polys++;
				if (!TestAndSetPolyBit(poly) &&
					Polygons[poly].TestSegmentUndirected(Vertices, *segment, &intersection, inDistance, outDistance)) {
					count++;
					intersection.Index = poly;
					if (intersection.Distance <= inDistance && (intersection.IsFront || intersection.Distance < inDistance)) {
						*in = intersection;
						in->Index = poly;
						inDistance = intersection.Distance;
					}
					if (intersection.Distance >= outDistance && (!intersection.IsFront || intersection.Distance > outDistance)) {
						*out = intersection;
						out->Index = poly;
						outDistance = intersection.Distance;
					}
				}
			}
		}
		if (count > 2)
			count = 2;
		return count;
	} else {
		unused.Distance = -1.0f;
		FindCells(segment);
		for (i = 0; i < NumCells; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
				int poly = *polys++;
				if (!TestAndSetPolyBit(poly) && Polygons[poly].TestSegmentDirected(Vertices, *segment, &unused, unused.Distance))
					return 1;
			}
		}
	}
	return 0;
}

// 0x005C9120
int phBoundTerrain::TestEdges(const phBoundPolygonal *other, const Matrix34 &otherMatrix, phEdgeIntersection *intersections, int *count) const
{
	float radius = other->Radius;
	float radius2 = radius * radius;
	int room = MaxIntersections;
	if (!Unknown8C) {
		*count = 0;
		return 0;
	}
	memset(EdgeBits, 0, (NumEdges + 7) >> 3);
	Vector3 center;
	center.Add(other->Offset, otherMatrix.d);
	FindCells(center, radius);
	for (int i = 0; i < NumCells; i++) {
		const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
		for (int j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
			int poly = *polys++;
			if (!TestAndSetPolyBit(poly)) {
				int numVertices = Polygons[poly].GetNumVertices();
				for (int k = numVertices - 1; k >= 0; k--) {
					int index = Polygons[poly].GetEdge(k);
					if (!TestAndSetEdgeBit(index)) {
						const phPolyPair &edge = Edges[index];
						const Vector3 &start = Vertices[edge.Vertex1];
						const Vector3 &end = Vertices[edge.Vertex2];
						if (phCollisionPrim::SegmentSphereTest(center, radius2, start, end)) {
							phSegment segment;
							segment.StartPos.DotTranspose(start, otherMatrix);
							otherMatrix.UnTransform(end, segment.EndPos);
							int numHits = other->FindIntersections(&segment, intersections, room > 1 ? intersections + 1 : 0);
							room -= numHits;
							for (int hit = numHits; hit; hit--, intersections++) {
								intersections->StartPos.Set(segment.StartPos);
								intersections->EndPos.Set(segment.EndPos);
								intersections->PolygonBound = other;
								intersections->Polygon = &other->Polygons[intersections->Index];
								intersections->Edge = index;
								intersections->EdgeBound = this;
								intersections->IsVertex = false;
								intersections->IsInterior = false;
								intersections->Vertex1 = edge.Vertex1;
								intersections->Vertex2 = edge.Vertex2;
								intersections->EdgeNormal = GetEdgeNormal(index, intersections->EdgeNormal);
							}
						}
					}
				}
			}
		}
	}
	*count = MaxIntersections - room;
	return *count;
}

// 0x005CA850
bool phBoundTerrain::TestImpactGeometry(phImpact *impact)
{
	int countA = 0;
	int countB = 0;
	if (TestBoundTerrainPoly(impact, IntersectionsA, &countA, IntersectionsB, &countB)) {
		Vector3 position(impact->MatrixB->d);
		return FindImpactsPolyToPoly(impact, position, countA, countB);
	}
	return false;
}
