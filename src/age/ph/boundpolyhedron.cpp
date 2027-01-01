// The file name is a guess: a message of the exe calls the class phBoundPolyhedron. Names: see bound.h.
#include "ph/bound.h"
#include "core/output.h"
#include "data/resource.h"
#include "ph/collisionprim.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/mathinertia.h"
#include "ph/octree.h"
#include "ph/polygon.h"
#include "ph/swap.h"
#include "ph/tolerance.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include "vector/vector4.h"
#include <float.h>
#include <malloc.h>

phEdgeIntersection IntersectionsB[MaxIntersections];
phEdgeIntersection IntersectionsA[MaxIntersections];

// The names from here to HasSameSign are ours.
inline float Square(float x)
{
	return x * x;
}

void BackupAbyPenetration(phSegment &segment, float penetration);
bool IsSimilar(const float &a, const float &b);

inline bool IsLess(float a, float b)
{
	if (a < b)
		return true;
	return false;
}

inline bool HasSameSign(float a, float b) { return (~GetSignBit(a) ^ GetSignBit(b)) & 1; }

// 0x005B3D10
phBoundPolygonal::phBoundPolygonal()
{
	Vertices = 0;
	Polygons = 0;
	Edges = 0;
	Unknown58 = 0;
	NumListPolygons = -1;
	ListPolygons = 0;
	NumListEdges = -1;
	ListEdges = 0;
	NumListVertices = -1;
	ListVertices = 0;
}

// 0x005B3D50
void BackupDispByPenetration(Vector3 &start, const Vector3 &end, float penetration)
{
	float dx = start.x - end.x;
	float dy = start.y - end.y;
	float dz = start.z - end.z;
	float dist2 = dx * dx + dy * dy + dz * dz;
	if (penetration * penetration < dist2) {
		start.Subtract(end);
		start.Scale(penetration * 1.5f / sqrtf(dist2) + 1.0f);
		start.Add(end);
	} else {
		start.Subtract(end);
		start.Scale(2.0f);
		start.Add(end);
	}
}

// 0x005B3E30
float phBoundPolygonal::MaxDot(const Vector3 &direction, const Matrix34 &matrix, Vector3 &local) const
{
	local.x = direction.Dot(matrix.a);
	local.y = direction.Dot(matrix.b);
	local.z = direction.Dot(matrix.c);
	float max = -FLT_MAX;
	for (int i = NumVertices - 1; i >= 0; i--) {
		float dot = local.x * Vertices[i].x + local.y * Vertices[i].y + local.z * Vertices[i].z;
		if (dot > max)
			max = dot;
	}
	return max + direction.Dot(matrix.d);
}

// 0x005B3EF0
float phBoundPolygonal::MinDot(const Vector3 &direction, const Matrix34 &matrix, Vector3 &local) const
{
	Vector3 opposite;
	opposite.Negate(direction);
	return -MaxDot(opposite, matrix, local);
}

// 0x005B3F30
float phBoundPolygonal::GetExtent(const Vector3 &direction) const
{
	Vector3 normal;
	normal.Normalize(direction);
	float max = 0.0f;
	for (int i = 0; i < NumVertices; i++) {
		float dot = normal.Dot(Vertices[i]);
		if (i == 0 || dot > max)
			max = dot;
	}
	return normal.Dot(Offset) + max;
}

// Whether the edge of a polygon, seen along an axis, passes a box around the origin at more than a distance.
// 0x005B3FC0
bool FUN_005b3fc0(float x1, float y1, float x2, float y2, float distance, float halfX, float halfY)
{
	float normalX = y2 - y1;
	float normalY = x1 - x2;
	if (normalX * x2 + normalY * y2 > 0.0f) {
		normalX = -normalX;
		normalY = -normalY;
	}
	if (normalX > 0.0f)
		halfX = -halfX;
	if (normalY > 0.0f)
		halfY = -halfY;
	float dot = (halfX - x2) * normalX + (halfY - y2) * normalY;
	if (dot < 0.0f)
		return false;
	return dot * dot > (normalX * normalX + normalY * normalY) * distance * distance;
}

// 0x005B41E0
bool phBoundPolygonal::FindEdgeIntersections(phImpact *impact, const Vector3 &offset, int &countA, int &countB) const
{
	const phBoundPolygonal *other = (const phBoundPolygonal *)impact->BoundB;
	const Matrix34 *matrixA = impact->MatrixA;
	const Matrix34 *matrixB = impact->MatrixB;
	Vector3 axisA;
	Vector3 axisB;
	float max = MaxDot(offset, *matrixA, axisA);
	float min = other->MinDot(offset, *matrixB, axisB);
	if (max < min)
		return false;
	float distanceB = matrixB->d.x * offset.x + matrixB->d.y * offset.y + matrixB->d.z * offset.z - max;
	float distanceA = min - (matrixA->d.x * offset.x + matrixA->d.y * offset.y + matrixA->d.z * offset.z);
	const Matrix34 *lastA = &impact->LastMatrixA;
	const Matrix34 *lastB = &impact->LastMatrixB;
	bool useLast = impact->Unknown08;
	TestBoundPolyPolyUseDotSmall(other, matrixA, lastA, matrixB, lastB, impact->Tolerance, IntersectionsA,
		&countA, distanceA, &axisA, useLast);
	other->TestBoundPolyPolyUseDotSmall(this, matrixB, lastB, matrixA, lastA, impact->Tolerance,
		IntersectionsB, &countB, distanceB, &axisB, useLast);
	return countA + countB > 0;
}

// 0x005B4330
void phBoundPolygonal::RewindSegments(bool useLast, const Matrix34 *matrix, const Matrix34 *lastMatrix, const Matrix34 *otherMatrix,
	const Matrix34 *lastOtherMatrix, Matrix34 *start, Matrix34 *end, int &vertex, int &edge) const
{
	Matrix34 inverse;
	if (useLast) {
		vertex = 0;
		inverse.FastInverse(*lastOtherMatrix);
		start->Dot(*lastMatrix, inverse);
	} else {
		vertex = NumVertices;
	}
	inverse.FastInverse(*otherMatrix);
	end->Dot(*matrix, inverse);
	edge = 0;
}

// 0x005B43B0
void phBoundPolygonal::RewindSegments(bool useLast, const Matrix34 *matrix, const Matrix34 *lastMatrix, Matrix34 *start, Matrix34 *end,
	int &vertex, int &edge) const
{
	if (useLast) {
		vertex = 0;
		start->Set(*lastMatrix);
	} else {
		vertex = NumVertices;
	}
	end->Set(*matrix);
	edge = 0;
}

// 0x005B4480
int phBoundPolygonal::GetNextSegment(phSegment &segment, int *index, const Matrix34 *start, const Matrix34 *end, float margin,
	float minDot, const Vector3 *axis, unsigned char *states, Vector3 *vertices, int &vertex, int &edge) const
{
	for (;;) {
		if (vertex < NumVertices) {
			if (states[vertex]) {
				vertex++;
				continue;
			}
			const Vector3 &position = Vertices[vertex];
			segment.StartPos.Dot(position, *start);
			segment.EndPos.Set(vertices[vertex]);
			BackupAbyPenetration(segment, margin);
			segment.Flag = 0;
			*index = vertex;
			vertex++;
			return -1;
		}
		if (edge < NumEdges) {
			int vertex1 = Edges[edge].Vertex1;
			int vertex2 = Edges[edge].Vertex2;
			int state1 = states[vertex1];
			int state2 = states[vertex2];
			Vector3 &position1 = vertices[vertex1];
			Vector3 &position2 = vertices[vertex2];
			if (state1 && state2) {
				edge++;
				continue;
			}
			if (state1 == 1) {
				const Vector3 &position = Vertices[vertex1];
				position1.Dot(position, *end);
				states[vertex1] = 2;
			}
			if (state2 == 1) {
				const Vector3 &position = Vertices[vertex2];
				position2.Dot(position, *end);
				states[vertex2] = 2;
			}
			segment.StartPos.Set(position1);
			segment.EndPos.Set(position2);
			segment.Flag = 1;
			*index = edge++;
			return 1;
		}
		return 0;
	}
}

// 0x005B46F0
void phBoundPolygonal::CheckSaveEdgeEdge(phEdgeIntersection *intersection, int index, bool isFirst, bool isSaved,
	const Vector3 &unknown74, const Vector3 &position, const Vector3 &point, const Vector3 &unknown80, float unknown8c, float distance2,
	bool unknown90_2, float unknown68, float maxUnknown68)
{
	if (intersection->IsInterior || intersection->Unknown90_7)
		return;
	float dot;
	if (isFirst) {
		Vector3 offset(point);
		offset.Subtract(intersection->Position);
		dot = offset.Dot(intersection->Normal);
		if (intersection->Unknown6C >= 0 && dot <= intersection->Unknown70 && intersection->Unknown68 <= maxUnknown68
			&& intersection->Unknown90_2)
			return;
	} else {
		if (isSaved)
			return;
		if (intersection->Depth * 1.2f < unknown8c)
			return;
		if (intersection->Unknown68 <= maxUnknown68)
			return;
		Vector3 offset(point);
		offset.Subtract(intersection->Position);
		dot = offset.Dot(intersection->Normal);
		if (intersection->Unknown6C >= 0) {
			if (dot * dot + distance2 * 4.0f
				>= Square(intersection->Unknown70) + Square(intersection->Unknown8C) * 4.0f)
				return;
		} else {
			if (dot * dot + distance2 >= intersection->Depth * intersection->Depth)
				return;
		}
	}
	intersection->Unknown68 = unknown68;
	intersection->Unknown80 = unknown80;
	intersection->Unknown90_2 = unknown90_2;
	intersection->Unknown8C = unknown8c;
	intersection->Unknown74 = unknown74;
	intersection->Unknown70 = dot;
	intersection->Unknown6C = index;
	intersection->Position.Set(position);
}

// Adds an intersection for each edge between two polygons that were hit, if the other bound has not hit it. Returns how many.
// 0x005B5020
int phBoundPolygonal::AddInteriorEdges(phEdgeIntersection *intersections, int count, const phEdgeIntersection *hits, int numHits) const
{
	int i;
	int numAdded = 0;
	for (i = 0; i < numHits; i++) {
		int index = hits[i].Index;
		int j;
		bool isKnown = false;
		for (j = 0; j < i; j++) {
			if (hits[j].Index == index) {
				isKnown = true;
				break;
			}
		}
		if (isKnown)
			continue;
		const phPolygon *polygon = hits[i].Polygon;
		int numVertices = polygon->GetNumVertices();
		bool isInside[4];
		for (j = 0; j < numVertices; j++) {
			int vertex = polygon->GetVertexIndex(j);
			isInside[j] = false;
			for (int k = 0; k < count; k++) {
				if (intersections[k].Vertex1 == vertex) {
					if (intersections[k].IsFront) {
						isInside[j] = false;
						break;
					}
					isInside[j] = true;
				} else if (intersections[k].Vertex2 == vertex) {
					if (!intersections[k].IsFront) {
						isInside[j] = false;
						break;
					}
					isInside[j] = true;
				}
			}
		}
		int corner1;
		int corner2;
		if (isInside[0]) {
			if (isInside[1]) {
				corner1 = 0;
				corner2 = 1;
			} else {
				if (!isInside[numVertices - 1])
					continue;
				corner1 = numVertices - 1;
				corner2 = 0;
			}
		} else if (isInside[1]) {
			if (!isInside[2] || (numVertices == 4 && isInside[3]))
				continue;
			corner1 = 1;
			corner2 = 2;
		} else {
			if (numVertices != 4 || !isInside[2] || !isInside[3])
				continue;
			corner1 = 2;
			corner2 = 3;
		}
		if (count + numAdded >= MaxIntersections)
			break;
		phEdgeIntersection &added = intersections[count + numAdded];
		added.Position.Zero();
		added.Normal.Set(1.0f, 0.0f, 0.0f);
		added.IsVertex = false;
		added.IsInterior = true;
		added.Edge = polygon->Edges[corner1];
		added.Distance = 0.0f;
		added.Vertex1 = polygon->GetVertexIndex(corner1);
		added.Vertex2 = polygon->GetVertexIndex(corner2);
		added.StartPos = Vertices[added.Vertex1];
		added.EndPos = Vertices[added.Vertex2];
		added.EdgeNormal = GetEdgeNormal(added.Edge);
		added.EdgeBound = this;
		added.Index = 0;
		added.Polygon = 0;
		numAdded++;
	}
	return numAdded;
}

// 0x005B52B0
void phBoundPolygonal::GetNextEdgeIsect(int &index, phEdgeIntersection *&intersection, bool isPair)
{
	if (isPair) {
		index += 2;
		intersection += 2;
	} else {
		index++;
		intersection++;
	}
}

// 0x005B52E0
void phBoundPolygonal::AddVertexContact(const phEdgeIntersection *intersection, phImpactContact *&contact, int &room, bool isA)
{
	// The original takes the length of the start minus itself, so that the last test is always false.
	if (room > 0 && (intersection->Unknown90_6 || intersection->Distance > 0.75f
		|| Square(intersection->Depth) < intersection->StartPos.Dist2(intersection->StartPos) * 0.04f)) {
		if (isA) {
			contact->Type = phImpactContact::POINT_FACE;
			contact->Normal = intersection->Normal;
			contact->IndexA = intersection->Vertex2;
			contact->IndexB = intersection->Index;
			contact->PositionA.Set(intersection->EndPos);
			contact->PositionB.Set(intersection->Position);
		} else {
			contact->Type = phImpactContact::FACE_POINT;
			contact->Normal.Negate(intersection->Normal);
			contact->IndexA = intersection->Index;
			contact->IndexB = intersection->Vertex2;
			contact->PositionA.Set(intersection->Position);
			contact->PositionB.Set(intersection->EndPos);
		}
		contact->PartA = -1;
		contact->PartB = -1;
		contact->Depth = intersection->Depth;
		room--;
		contact++;
	}
}

// Takes intersections from the space of one bound to another. Our name.
// 0x005B5440
static void TransformIntersections(const Matrix34 &matrix, phEdgeIntersection *intersections, int count)
{
	for (int i = 0; i < count; i++) {
		phEdgeIntersection &intersection = intersections[i];
		matrix.Transform(intersection.StartPos);
		matrix.Transform(intersection.EndPos);
		if (!intersection.IsInterior) {
			matrix.Transform(intersection.Position);
			matrix.Transform3x3(intersection.Normal);
		} else {
			matrix.Transform3x3(intersection.EdgeNormal);
		}
	}
}

// 0x005B5E80
void phBoundPolygonal::ResetVertNeedsH(phEdgeIntersection *a, phEdgeIntersection *b, bool isPairA, bool isPairB)
{
	a->NeedsH = false;
	if (isPairA)
		a[1].NeedsH = false;
	if (b) {
		b->NeedsH = false;
		if (isPairB)
			b[1].NeedsH = false;
	}
}

// 0x005B5EC0
void phBoundPolygonal::ResetVertNeedsH(phEdgeIntersection *a, phEdgeIntersection *b, bool isPairA, bool isPairB, float depth)
{
	depth *= 0.5f;
	if (a->Depth > depth)
		a->NeedsH = false;
	if (isPairA && a[1].Depth > depth)
		a[1].NeedsH = false;
	if (b) {
		if (b->Depth > depth)
			b->NeedsH = false;
		if (isPairB && b[1].Depth > depth)
			b[1].NeedsH = false;
	}
}

// 0x005B6380
float phBoundPolygonal::GetVolume() const
{
	float volume = 0.0f;
	for (int i = 0; i < NumPolygons; i++) {
		const phPolygon &polygon = Polygons[i];
		float height = polygon.Normal.Dot(Vertices[polygon.GetVertexIndex(0)]);
		volume += height * polygon.Area;
	}
	return volume * (1.0f / 3.0f);
}

// 0x005B63D0
Vector3 phBoundPolygonal::ComputeAngInertia(float mass) const
{
	Vector3 angInertia;
	ComputePolyhedronAngInertia(mass, Vertices, Polygons, NumPolygons, Centroid, angInertia, 0, 0);
	return angInertia;
}

// 0x005B6420
bool phBoundPolygonal::DetectSegment(const phSegment *segment, float maxDistance) const
{
	for (int i = NumPolygons - 1; i >= 0; i--) {
		phIntersection intersection;
		if (Polygons[i].TestSegmentDirected(Vertices, *segment, &intersection, maxDistance))
			return true;
	}
	return false;
}

// 0x005B6480
bool phBoundPolygonal::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	if (!intersection || segment->Flag == 2)
		return DetectSegment(segment, maxDistance);
	bool isHit = false;
	for (int i = NumPolygons - 1; i >= 0; i--) {
		if (Polygons[i].TestSegmentDirected(Vertices, *segment, intersection, maxDistance)) {
			isHit = true;
			intersection->Index = i;
			maxDistance = intersection->Distance;
		}
	}
	return isHit;
}

// 0x005B6510
bool phBoundPolygonal::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	return phCollisionPrim::SphereToPolygonal(center, radius, this, position, normal, depth);
}

// 0x005B6540
bool phBoundPolygonal::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position,
	Vector3 &normal, float &depth, bool isSweep) const
{
	return phCollisionPrim::HotdogToPolygonal(center, axis, radius, length, this, position, normal, depth, isSweep);
}

// 0x005B6580
void phBoundPolygonal::GetAllSegments(float radius2, DispSegment *dispSegment, Segment *segment, const Matrix34 &matrix, float minDot,
	const Vector3 &axis, unsigned char *states, const Vector4 *points, int &numDispSegments, int &numSegments) const
{
	int i;
	for (i = NumVertices - 1; i >= 0; i--)
		states[i] = IsLess(Vertices[i].Dot(axis), minDot);
	numDispSegments = 0;
	if (dispSegment) {
		for (i = NumVertices - 1; i >= 0; i--) {
			if (!states[i]) {
				const Vector3 &vertex = Vertices[i];
				dispSegment->Start.Dot(vertex, matrix);
				if (phCollisionPrim::SegmentSphereTest(radius2, dispSegment->Start, (const Vector3 &)points[i])) {
					dispSegment->Vertex = i;
					dispSegment->Polygon = 0xffff;
					dispSegment->Distance = 2.0f;
					dispSegment++;
					numDispSegments++;
				}
			}
		}
	}
	numSegments = 0;
	for (i = NumEdges - 1; i >= 0; i--) {
		int vertex1 = Edges[i].Vertex1;
		int vertex2 = Edges[i].Vertex2;
		if (!states[vertex1] || !states[vertex2]) {
			if (phCollisionPrim::SegmentSphereTest(radius2, (const Vector3 &)points[vertex1], (const Vector3 &)points[vertex2])) {
				states[vertex1] <<= states[vertex1] & 1;
				states[vertex2] <<= states[vertex2] & 1;
				segment->Edge = i;
				segment->InPolygon = 0xffff;
				segment->OutPolygon = 0xffff;
				segment->InDistance = 2.0f;
				segment->OutDistance = -1.0f;
				segment++;
				numSegments++;
			}
		}
	}
}

// 0x005B7230
float phBoundPolygonal::ComputeDistance(const Vector3 &point, int index, Vector3 &normal) const
{
	Vector3 edge;
	const phPolygon &polygon = Polygons[index];
	normal.Set(polygon.Normal);
	Vector3 offset(point);
	int last = polygon.GetVertexIndex(0);
	offset.Subtract(Vertices[last]);
	float distance = offset.Dot(normal);
	for (int i = polygon.GetNumVertices() - 1; i >= 0; i--) {
		int vertex = polygon.GetVertexIndex(i);
		edge.Subtract(Vertices[vertex], Vertices[last]);
		offset.Subtract(point, Vertices[vertex]);
		edge.Cross(offset);
		if (!HasSameSign(edge.Dot(normal), distance)) {
			int previous = polygon.GetVertexIndex(0);
			float t = 0.0f;
			float min = FLT_MAX;
			for (i = polygon.GetNumVertices() - 1; i >= 0; i--) {
				vertex = polygon.GetVertexIndex(i);
				edge.Subtract(Vertices[vertex], Vertices[previous]);
				t = FindTValueSegToPoint(Vertices[vertex], edge, point);
				if (t <= 0.0f) {
					offset.Subtract(point, Vertices[vertex]);
				} else if (t >= 1.0f) {
					offset.Subtract(point, Vertices[previous]);
				} else {
					edge.Scale(t);
					edge.Add(Vertices[vertex]);
					offset.Subtract(point, edge);
				}
				t = offset.Length2();
				if (t < min) {
					min = t;
					normal.Set(offset);
				}
				previous = vertex;
			}
			// The original takes the last one, not the smallest.
			float length = sqrtf(t);
			normal.Scale(1.0f / length);
			return length;
		}
		last = vertex;
	}
	return fabsf(distance);
}

// 0x005B75C0
phBoundPolygonal::phBoundPolygonal(datResource &resource) : phBound(resource)
{
	resource.Place(Vertices);
	resource.Place(Polygons);
	resource.Place(Edges);
	ListPolygons = 0;
	NumListPolygons = -1;
	ListEdges = 0;
	NumListEdges = -1;
	ListVertices = 0;
	NumListVertices = -1;
}

// 0x005B7CB0
void phBoundPolygonal::TestBoundPolyPolyUseDot(const phBoundPolygonal *other, const Matrix34 *matrix, const Matrix34 *lastMatrix,
	const Matrix34 *otherMatrix, const Matrix34 *lastOtherMatrix, float margin, phEdgeIntersection *intersections, int *count,
	float minDot, const Vector3 *axis, bool useLast) const
{
	phEdgeIntersection *intersection = intersections;
	int room = MaxIntersections;
	unsigned char *states = (unsigned char *)_alloca(NumVertices);
	Vector3 *vertices = (Vector3 *)_alloca(NumVertices * sizeof(Vector3));
	int vertex;
	int edge;
	Matrix34 start;
	Matrix34 end;
	if (otherMatrix)
		RewindSegments(useLast, matrix, lastMatrix, otherMatrix, lastOtherMatrix, &start, &end, vertex, edge);
	else
		RewindSegments(useLast, matrix, lastMatrix, &start, &end, vertex, edge);
	for (int i = NumVertices - 1; i >= 0; i--) {
		const Vector3 &vertex = Vertices[i];
		states[i] = IsLess(axis->Dot(vertex), minDot);
		if (!states[i]) {
			const Vector3 &position = Vertices[i];
			vertices[i].Dot(position, end);
		}
	}
	while (room >= 2) {
		phSegment segment;
		int index;
		int type = GetNextSegment(segment, &index, &start, &end, margin, minDot, axis, states, vertices, vertex, edge);
		if (type == 0)
			break;
		int numHits;
		switch (segment.Flag) {
		case 0:
			numHits = other->TestSegment(&segment, intersection, 2.0f);
			break;
		case 1:
			numHits = other->FindIntersections(&segment, intersection, room > 1 ? intersection + 1 : 0);
			break;
		default:
			Quitf("phBoundPolyhedron:TestBoundPolyPolyUseDot - bad segment type");
			numHits = 0;
		}
		room -= numHits;
		for (; numHits; numHits--, intersection++) {
			intersection->StartPos = segment.StartPos;
			intersection->EndPos = segment.EndPos;
			intersection->Polygon = &other->Polygons[intersection->Index];
			intersection->Edge = index;
			intersection->EdgeBound = this;
			intersection->IsInterior = false;
			if (type > 0) {
				intersection->IsVertex = false;
				const phPolyPair &hitEdge = Edges[index];
				intersection->Vertex1 = hitEdge.Vertex1;
				intersection->Vertex2 = hitEdge.Vertex2;
				intersection->EdgeNormal = GetEdgeNormal(index);
				matrix->Transform3x3(intersection->EdgeNormal);
			} else {
				intersection->IsVertex = true;
				intersection->Vertex1 = -1;
				intersection->Vertex2 = index;
			}
		}
	}
	*count = MaxIntersections - room;
}

// 0x005B9CE0
int phBoundPolygonal::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	bool isAny = !in || segment->Flag == 3;
	float inDistance = 2.0f;
	float outDistance = -1.0f;
	int count = 0;
	int numPolygons = !Unknown58 ? NumPolygons : NumListPolygons;
	for (int i = numPolygons - 1; i >= 0; i--) {
		int index = !Unknown58 ? i : ListPolygons[i];
		phEdgeIntersection hit;
		const phPolygon &polygon = Polygons[index];
		if (polygon.TestSegmentUndirected(Vertices, *segment, &hit, inDistance, outDistance)) {
			count++;
			if (hit.Distance <= inDistance && (hit.IsFront || hit.Distance < inDistance)) {
				if (isAny)
					return 1;
				*in = hit;
				in->Index = index;
				inDistance = hit.Distance;
			}
			if (hit.Distance >= outDistance && (!hit.IsFront || hit.Distance > outDistance)) {
				if (isAny)
					return 1;
				if (out) {
					*out = hit;
					out->Index = index;
					outDistance = hit.Distance;
				}
			}
		}
	}
	if (count > 2)
		count = 2;
	return count;
}

// 0x005B9E80
bool phBoundPolygonal::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	phSegment segment;
	segment.Flag = 0;
	segment.StartPos.Set(point);
	segment.EndPos.Set(point);
	segment.EndPos.y += 2.0f * Radius;
	phIntersection hits[2];
	int count = FindIntersections(&segment, &hits[0], &hits[1]);
	if (count > 0) {
		// The original compares each one with FLT_MAX, not with the smallest so far.
		intersection->Depth = FLT_MAX;
		int first = 0;
		int i;
		for (i = 0; i < count; i++) {
			if (hits[i].Depth < FLT_MAX)
				first = i;
		}
		if (Polygons[hits[first].Index].Normal.y < 0.0f)
			return false;
		Vector3 polygonNormal(ORIGIN);
		Vector3 normal(ORIGIN);
		int polygon = 0;
		float min = FLT_MAX;
		for (i = 0; i < NumPolygons; i++) {
			float distance = ComputeDistance(point, i, polygonNormal);
			if (distance < min) {
				min = distance;
				polygon = i;
				normal.Set(polygonNormal);
			}
		}
		intersection->Set(point, normal, 0.0f, min, polygon, false, 0);
		return true;
	}
	return false;
}

// 0x005BBF30
bool phBoundPolygonal::FindImpactsPolyToPoly(phImpact *impact, const Vector3 &offset, int &countA, int &countB) const
{
	int numAddedA = AddInteriorEdges(IntersectionsA, countA, IntersectionsB, countB);
	const phBoundPolygonal *boundB = (const phBoundPolygonal *)impact->BoundB;
	int numAddedB = boundB->AddInteriorEdges(IntersectionsB, countB, IntersectionsA, countA);
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	TransformIntersections(matrixA, IntersectionsB, countB);
	TransformIntersections(matrixB, IntersectionsA, countA);
	if (numAddedA) {
		TransformIntersections(matrixA, &IntersectionsA[countA], numAddedA);
		countA += numAddedA;
	}
	if (numAddedB) {
		TransformIntersections(matrixB, &IntersectionsB[countB], numAddedB);
		countB += numAddedB;
	}
	return FindImpacts(boundB, offset, &matrixA, &impact->LastMatrixA, &matrixB, &impact->LastMatrixB, countA, countB, impact);
}

// 0x005BC050
bool phBoundPolygonal::TestImpactGeometry(phImpact *impact)
{
	bool isHit = false;
	int countA = 0;
	int countB = 0;
	Vector3 offset(impact->MatrixB->d);
	offset.Subtract(impact->MatrixA->d);
	if (FindEdgeIntersections(impact, offset, countA, countB))
		isHit = FindImpactsPolyToPoly(impact, offset, countA, countB);
	return isHit;
}

// 0x005BC100
void phBoundPolygonal::Copy(const phBound *bound)
{
	const phBoundPolygonal *other = (const phBoundPolygonal *)bound;
	Vector3 *vertices = Vertices;
	phPolyPair *edges = Edges;
	phPolygon *polygons = Polygons;
	*this = *other;
	if (phConfig::IsRefCountingEnabled())
		RefCount = 0;
	Vertices = vertices;
	Edges = edges;
	Polygons = polygons;
	int i;
	for (i = 0; i < NumVertices; i++)
		Vertices[i].Set(other->Vertices[i]);
	for (i = 0; i < NumEdges; i++)
		Edges[i].Set(other->Edges[i]);
	for (i = 0; i < NumPolygons; i++)
		Polygons[i].Copy(other->Polygons[i]);
}

// 0x005C5520
bool phBoundPolygonal::TestImpactBox(phImpact *impact)
{
	return TestImpactGeometry(impact);
}
