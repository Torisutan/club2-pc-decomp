// Not exact yet, from src/age/ph/boundpolyhedron.cpp. The numbers are for the drafts at their places in src: alone, the calls to functions
// of the file without a body here get other registers.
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
#include "data/timemgr.h"

inline bool HasSameSign(float a, float b) { return (~GetSignBit(a) ^ GetSignBit(b)) & 1; }
inline float Square(float x)
{
	return x * x;
}
bool FUN_005b3fc0(float x1, float y1, float x2, float y2, float distance, float halfX, float halfY);
void BackupDispByPenetration(Vector3 &start, const Vector3 &end, float penetration);
void MakeBsInside(phEdgeIntersection *intersections, int count);
void FUN_005bdd50(const Matrix34 &last, const Matrix34 &matrix, const Vector3 &point, Vector3 &moved);
void FUN_005bd9d0(const Vector3 &startA, const Vector3 &endA, const Vector3 &directionA, const Vector3 &startB, const Vector3 &endB,
	const Vector3 &directionB, Vector3 &normal, Vector3 &positionA, Vector3 &positionB, float *distance, bool *isHit);

// Limit reached. Only the last two sign tests differ: the original loads closest.y (closest.z) first and stores both arguments, ours loses one of
// the two dead stores. HasSameSign has to take its arguments by value. TestBoundPolyPolyUseDotSmall calls it.
// Whether a segment misses the corner of a box around the origin that is nearest to it, by more than a distance and on the outside.
// 0x005B4080
bool FUN_005b4080(const Vector3 &dir, const Vector3 &start, const Vector3 &halfSize, float distance)
{
	float t;
	Vector3 closest;
	FindClosestPointSegToOrigin(start, dir, &closest, &t);
	Vector3 corner(halfSize);
	if (closest.x < 0.0f)
		corner.x = -corner.x;
	if (closest.y < 0.0f)
		corner.y = -corner.y;
	if (closest.z < 0.0f)
		corner.z = -corner.z;
	Vector3 offset;
	FindClosestPointSegToPoint(start, dir, corner, &offset, &t);
	offset.Subtract(corner);
	if (offset.Mag2() > distance * distance && HasSameSign(offset.x, closest.x) && HasSameSign(offset.y, closest.y)
		&& HasSameSign(offset.z, closest.z))
		return true;
	return false;
}

// Limit reached. 587 of 590 instructions, frame right. The original keeps the number of corners in edx and the index in esi, reads
// bound->Vertices again in the loop, and the terms of the Dot3x3 products have another order. The names are ours.

// 0x00653E54. phBoundPolygonal::COSINEFACTOR in the Midtown Madness 2 linker map.
static const float CosineFactor = 0.04f;

// Looks for the edge of the polygon that the edge of an intersection slides over when it moves along: the first one on the way, or else
// the nearest one. Returns whether the two edges touch. Our name.
// 0x005B48B0
bool FindSlideEdge(const phEdgeIntersection *intersection, const Vector3 &movement, float radius, const Matrix34 &polygonMatrix,
	const Matrix34 &matrix, const Vector3 &direction, Vector3 &normal, Vector3 &position, float *depth, int *edge, bool *isOnWay)
{
	const phPolygon *polygon = intersection->Polygon;
	Vector3 localNormal;
	localNormal.Dot3x3Transpose(intersection->EdgeNormal, matrix);
	if (localNormal.Dot(polygon->Normal) > 0.0f)
		return false;
	Vector3 point(intersection->Position);
	Vector3 localMovement(movement);
	localMovement.Dot3x3(matrix);
	point.Dot(matrix);
	Vector3 localDirection(direction);
	localDirection.Dot3x3(matrix);
	Vector3 slide;
	slide.Scale(localDirection, -localDirection.Dot(localMovement));
	slide.Add(localMovement);
	Vector3 cross;
	cross.Cross(localDirection, polygon->Normal);
	float mag2 = cross.Mag2();
	float cosine = fabsf(polygon->Normal.Dot(localDirection));
	if (cosine != 0.0f) {
		if (!(mag2 < 1e-6f)) {
			Vector3 side;
			side.Scale(cross, -(slide.Dot(cross) / mag2));
			side.Add(slide);
			cosine = 1.0f / cosine - 1.0f;
			slide.AddScaled(side, cosine);
		}
	} else {
		slide.Zero();
	}
	const phBoundPolygonal *bound = (const phBoundPolygonal *)intersection->PolygonBound;
	int isQuad = polygon->IsQuad();
	Vector3 previous(bound->Vertices[polygon->GetVertexIndex(isQuad + 2)]);
	int numVertices = isQuad + 3;
	float minTime = FLT_MAX;
	float minDistance = FLT_MAX;
	int firstSide = -1;
	int nearestSide = -1;
	for (int i = 0; i < numVertices; i++) {
		const Vector3 &vertex = bound->Vertices[polygon->GetVertexIndex(i)];
		previous.Subtract(vertex);
		previous.Normalize();
		Vector3 sideNormal;
		sideNormal.Cross(previous, polygon->Normal);
		Vector3 offset;
		offset.Subtract(point, vertex);
		float distance = offset.Dot(sideNormal);
		float left = distance - radius;
		if (left < 0.0f)
			left = 0.0f;
		float speed = slide.Dot(sideNormal);
		if (speed > 0.0f && speed * minTime > left) {
			firstSide = i;
			minTime = left / speed;
		}
		if (distance < minDistance) {
			minDistance = distance;
			nearestSide = i;
		}
		previous.Set(vertex);
	}
	int corner;
	if (minTime < datTimeManager::GetSeconds() * 1.5f) {
		corner = firstSide;
		*isOnWay = true;
	} else {
		*isOnWay = false;
		if (nearestSide < 0)
			return false;
		corner = nearestSide;
	}
	int side = corner > 0 ? corner - 1 : numVertices - 1;
	Vector3 start(bound->Vertices[intersection->Polygon->GetVertexIndex(side)]);
	start.Dot(polygonMatrix);
	Vector3 end(bound->Vertices[intersection->Polygon->GetVertexIndex(corner)]);
	end.Dot(polygonMatrix);
	Vector3 sideDirection;
	sideDirection.Subtract(end, start);
	Vector3 edgeDirection(intersection->EndPos);
	edgeDirection.Subtract(intersection->StartPos);
	Vector3 positionA, positionB;
	bool isHit;
	FUN_005bd9d0(start, end, sideDirection, intersection->StartPos, intersection->EndPos, edgeDirection, normal, positionA, positionB,
		depth, &isHit);
	if (isHit) {
		const phBoundPolygonal *edgeBound = (const phBoundPolygonal *)intersection->EdgeBound;
		float cosine = edgeBound->GetEdgeCosine(intersection->Edge);
		if (normal.Dot(intersection->EdgeNormal) < CosineFactor + 0.001f - cosine) {
			int sideEdge = polygon->Edges[side];
			Vector3 middle;
			middle.Add(positionA, positionB);
			position.Scale(middle, 0.5f);
			*edge = sideEdge;
			return true;
		}
	}
	return false;
}

// Limit reached. The original keeps worldNormal in memory (frame 0x40), ours leaves it on the FPU stack (frame 0x34).
// All vectors at the top of the function: no change.
// Removes the contacts of the corners of two edges that touch, if the edge normal and the edge go to different sides. Returns how many.
// 0x005B5F50
int phBoundPolygonal::RemoveVertexContacts(phImpact *impact, int count, int edgeA, int edgeB) const
{
	const phBoundPolygonal *other = (const phBoundPolygonal *)impact->BoundB;
	int vertexA1 = Edges[edgeA].Vertex1;
	int vertexA2 = Edges[edgeA].Vertex2;
	int vertexB1 = other->Edges[edgeB].Vertex1;
	int vertexB2 = other->Edges[edgeB].Vertex2;
	int numRemoved = 0;
	for (int i = impact->NumOldContacts; i < count; i++) {
		const phImpactContact &contact = impact->Contacts[i];
		Vector3 direction;
		Vector3 worldDirection;
		Vector3 worldNormal;
		if (contact.Type == phImpactContact::POINT_FACE) {
			if (contact.IndexA == vertexA1)
				direction.Subtract(Vertices[vertexA1], Vertices[vertexA2]);
			else if (contact.IndexA == vertexA2)
				direction.Subtract(Vertices[vertexA2], Vertices[vertexA1]);
			else
				continue;
			impact->MatrixA->Transform3x3(direction, worldDirection);
			direction.Set(GetEdgeNormal(edgeA, direction));
			impact->MatrixA->Transform3x3(direction, worldNormal);
			direction.Set(contact.Normal);
			float dot = worldDirection.Dot(direction);
			if (fabsf(dot) > 1e-6f && !HasSameSign(worldNormal.Dot(direction), dot)) {
				impact->RemoveContact(i);
				numRemoved++;
				count--;
			}
		} else {
			if (contact.IndexB == vertexB1)
				direction.Subtract(other->Vertices[vertexB1], other->Vertices[vertexB2]);
			else if (contact.IndexB == vertexB2)
				direction.Subtract(other->Vertices[vertexB2], other->Vertices[vertexB1]);
			else
				continue;
			impact->MatrixB->Transform3x3(direction, worldDirection);
			// The original asks this bound, not the other one.
			direction.Set(GetEdgeNormal(edgeB, direction));
			impact->MatrixB->Transform3x3(direction, worldNormal);
			direction.Negate(contact.Normal);
			float dot = worldDirection.Dot(direction);
			if (fabsf(dot) > 1e-6f && !HasSameSign(worldNormal.Dot(direction), dot)) {
				impact->RemoveContact(i);
				numRemoved++;
				count--;
			}
		}
	}
	return numRemoved;
}

// Limit reached (about 17 variants). Frame (0xF8) and number of instructions (953) right; 210 lines, 38 without the stack slots. corner and normal have to be
// Vector4: that gives the two holes of the frame. Left: the slot of the counter of the last loop, and the slots of some scalars.

// Our name.
inline int HasOppositeSign(const float &a, const float &b) { return (*(const int *)&a ^ *(const int *)&b) & 0x80000000; }

// 0x005B6790
void phBoundPolygonal::TestBoundPolyPolyUseDotSmall(const phBoundPolygonal *other, const Matrix34 *matrix, const Matrix34 *lastMatrix,
	const Matrix34 *otherMatrix, const Matrix34 *lastOtherMatrix, float margin, phEdgeIntersection *intersections, int *count,
	float minDot, const Vector3 *axis, bool useLast) const
{
	unsigned char *states = (unsigned char *)_alloca(NumVertices);
	int numPoints = (NumVertices + 3) & ~3;
	Vector4 *points = (Vector4 *)_alloca(numPoints * sizeof(Vector4));
	float *dots = (float *)_alloca(numPoints * sizeof(float));
	Segment *segments = (Segment *)_alloca(NumEdges * sizeof(Segment));
	DispSegment *dispSegments;
	Matrix34 inverse;
	Matrix34 toOther;
	Matrix34 lastToOther;
	inverse.FastInverse(*otherMatrix);
	toOther.Dot(*matrix, inverse);
	if (useLast) {
		dispSegments = (DispSegment *)_alloca(NumVertices * sizeof(DispSegment));
		inverse.FastInverse(*lastOtherMatrix);
		lastToOther.Dot(*lastMatrix, inverse);
	} else {
		dispSegments = 0;
	}
	toOther.Transform4(Vertices, points, (NumVertices + 3) & ~3);
	int numDispSegments;
	int numSegments;
	float radius = other->GetOverhang();
	GetAllSegments(radius * radius, dispSegments, segments, lastToOther, minDot, *axis, states, points, numDispSegments, numSegments);

	const Vector3 *vertices = other->Vertices;
	const phPolygon *polygons = other->Polygons;
	int i;
	for (i = other->NumPolygons - 1; i >= 0; i--) {
		const phPolygon &polygon = polygons[i];
		Vector4 corner;
		corner.Set(vertices[polygon.GetVertexIndex(0)], 1.0f);
		Vector4 normal;
		normal.Set(polygon.Normal, 1.0f);
		int j;
		for (j = NumVertices - 1; j >= 0; j--) {
			if (states[j] != 1) {
				Vector3 offset;
				offset.Set(points[j].x - corner.x, points[j].y - corner.y, points[j].z - corner.z);
				dots[j] = offset.Dot((const Vector3 &)normal);
			}
		}
		for (j = numDispSegments - 1; j >= 0; j--) {
			DispSegment &segment = dispSegments[j];
			int vertex = segment.Vertex;
			if (dots[vertex] < 0.0f) {
				Vector3 offset;
				offset.Set(segment.Start.x - corner.x, segment.Start.y - corner.y, segment.Start.z - corner.z);
				float dot = offset.Dot((const Vector3 &)normal);
				if (!(dot > 0.0f)) {
					if (dot <= margin * -1.5f)
						continue;
					BackupDispByPenetration(segment.Start, (const Vector3 &)points[vertex], margin);
					offset.Set(segment.Start.x - corner.x, segment.Start.y - corner.y, segment.Start.z - corner.z);
					dot = offset.Dot((const Vector3 &)normal);
				}
				if (dot > 0.0f) {
					float change = dot - dots[vertex];
					if (change != 0.0f) {
						float t = dot / change;
						if (t < segment.Distance && polygon.DetectSegmentDirected(vertices, segment.Start, (const Vector3 &)points[vertex])) {
							segment.Distance = t;
							segment.Polygon = i;
							segment.Depth = -dots[vertex];
						}
					}
				}
			}
		}
		for (j = numSegments - 1; j >= 0; j--) {
			Segment &segment = segments[j];
			int vertex1 = Edges[segment.Edge].Vertex1;
			int vertex2 = Edges[segment.Edge].Vertex2;
			if (HasOppositeSign(dots[vertex1], dots[vertex2])) {
				float change = dots[vertex1] - dots[vertex2];
				if (change != 0.0f) {
					float t = dots[vertex1] / change;
					if ((t > segment.OutDistance || t < segment.InDistance)
						&& polygon.DetectSegmentUndirected(vertices, (const Vector3 &)points[vertex1], (const Vector3 &)points[vertex2])) {
						if (t <= segment.InDistance && (dots[vertex1] > 0.0f || t < segment.InDistance)) {
							segment.InPolygon = i;
							segment.InDistance = t;
							if (dots[vertex1] >= 0.0f)
								segment.InDepth = -dots[vertex2];
							else
								segment.InDepth = dots[vertex1];
						}
						if (t >= segment.OutDistance && (dots[vertex1] < 0.0f || t > segment.OutDistance)) {
							segment.OutPolygon = i;
							segment.OutDistance = t;
							if (dots[vertex1] >= 0.0f)
								segment.OutDepth = -dots[vertex2];
							else
								segment.OutDepth = dots[vertex1];
						}
					}
				}
			}
		}
	}

	int numHits = 0;
	for (i = 0; i < numDispSegments; i++) {
		const DispSegment &segment = dispSegments[i];
		if (segment.Polygon != 0xffff) {
			numHits++;
			int vertex = segment.Vertex;
			intersections->Distance = segment.Distance;
			intersections->Depth = segment.Depth;
			intersections->IsFront = true;
			intersections->StartPos.Set(segment.Start);
			intersections->EndPos.Set((const Vector3 &)points[vertex]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = other;
			intersections->Index = segment.Polygon;
			intersections->Polygon = &other->Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->EdgeBound = this;
			intersections->Edge = vertex;
			intersections->IsVertex = true;
			intersections->IsInterior = false;
			intersections->Vertex1 = -1;
			intersections->Vertex2 = vertex;
			intersections++;
		}
	}
	for (i = 0; i < numSegments; i++) {
		const Segment &segment = segments[i];
		if (segment.InPolygon != 0xffff) {
			numHits++;
			intersections->Distance = segment.InDistance;
			if (segment.InDepth <= 0.0f) {
				intersections->Depth = -segment.InDepth;
				intersections->IsFront = false;
			} else {
				intersections->Depth = segment.InDepth;
				intersections->IsFront = true;
			}
			int edge = segment.Edge;
			const phPolyPair &pair = Edges[edge];
			intersections->StartPos.Set((const Vector3 &)points[pair.Vertex1]);
			intersections->EndPos.Set((const Vector3 &)points[pair.Vertex2]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = other;
			intersections->Index = segment.InPolygon;
			intersections->Polygon = &other->Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = edge;
			intersections->EdgeBound = this;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = pair.Vertex1;
			intersections->Vertex2 = pair.Vertex2;
			intersections->EdgeNormal = GetEdgeNormal(edge);
			matrix->Transform3x3(intersections->EdgeNormal);
			intersections++;
		}
		if (segment.OutPolygon != 0xffff && segment.OutPolygon != segment.InPolygon) {
			numHits++;
			intersections->Distance = segment.OutDistance;
			if (segment.OutDepth <= 0.0f) {
				intersections->Depth = -segment.OutDepth;
				intersections->IsFront = false;
			} else {
				intersections->Depth = segment.OutDepth;
				intersections->IsFront = true;
			}
			int edge = segment.Edge;
			const phPolyPair &pair = Edges[edge];
			intersections->StartPos.Set((const Vector3 &)points[pair.Vertex1]);
			intersections->EndPos.Set((const Vector3 &)points[pair.Vertex2]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = other;
			intersections->Index = segment.OutPolygon;
			intersections->Polygon = &other->Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = edge;
			intersections->EdgeBound = this;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = pair.Vertex1;
			intersections->Vertex2 = pair.Vertex2;
			intersections->EdgeNormal = GetEdgeNormal(edge);
			matrix->Transform3x3(intersections->EdgeNormal);
			intersections++;
		}
	}
	*count = numHits;
}

// Limit reached (about 19 variants). Frame right, 16 lines: the order of the terms in the y and z row of worldOffset, and the order of the
// two factors in polygonNormal.Dot(movement). All vectors at the top of the function and part used again for the index of the element gave the frame.
// 0x005B7620
bool phBoundPolygonal::TestImpactSphere(phImpact *impact)
{
	Vector3 center, worldOffset, localOffset, worldMovement, movement, positionA, positionB, normal, start, difference, offset, polygonNormal;
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &matrixA = *impact->MatrixA;
	const phBound *boundB = impact->BoundB;
	offset.Set(matrixB.d);
	offset.Subtract(matrixA.d);
	center.Dot3x3Transpose(offset, matrixA);
	if (boundB->IsOffset) {
		matrixB.Transform3x3(boundB->Offset, worldOffset);
		matrixA.UnTransform3x3(worldOffset, localOffset);
		center.Add(localOffset);
	}
	FUN_0060f2b0(matrixA, impact->LastMatrixA, impact->LastMatrixB, offset, worldMovement);
	matrixA.UnTransform3x3(worldMovement, movement);
	bool isHit = false;
	int numPolygons = !Unknown58 ? NumPolygons : NumListPolygons;
	for (int i = 0; i < numPolygons; i++) {
		int index = Unknown58 ? ListPolygons[i] : i;
		int numVertices = Polygons[index].GetNumVertices();
		Vector3 vertices[4];
		for (int j = 0; j < numVertices; j++)
			vertices[j].Set(Vertices[Polygons[index].GetVertexIndex(j)]);
		polygonNormal.Set(Polygons[index].Normal);
		float radius = boundB->Radius;
		int part;
		float depth;
		int type;
		int result = FUN_0060db90(center, radius, vertices, numVertices, polygonNormal, positionB, positionA, &part, normal, &depth);
		if (result == 0) {
			normal.Negate();
			part = Polygons[index].GetVertexIndex(part);
			type = phImpactContact::POINT_FACE;
		} else if (result == 1) {
			normal.Negate();
			part = Polygons[index].Edges[part];
			type = phImpactContact::EDGE_EDGE;
		} else if (result == 2) {
			normal.Negate();
			part = index;
			type = phImpactContact::FACE_POINT;
		} else if (polygonNormal.Dot(movement) < 0.0f) {
			start.Subtract(center, movement);
			phSegment segment;
			segment.Set(start, center);
			phIntersection intersection;
			if (!Polygons[index].TestSegmentDirected(Vertices, segment, &intersection, 2.0f))
				continue;
			positionB.Set(center);
			positionB.SubtractScaled(polygonNormal, boundB->Radius);
			difference.Subtract(vertices[0], positionB);
			depth = difference.DotProduct(polygonNormal);
			positionA.AddScaled(positionB, polygonNormal, depth);
			normal.Negate(polygonNormal);
			part = index;
			type = phImpactContact::FACE_POINT;
		} else {
			continue;
		}
		isHit = true;
		if (impact->AddContact(0, 1, positionA, positionB, normal, depth, type, part, 0, true, ORIGIN, ORIGIN))
			break;
	}
	impact->RemoveOpposite(worldMovement);
	return isHit;
}

// Limit reached (about 20 variants). 576 of 577 instructions, 31 lines without the stack slots. The frame is 0xC4, in the original 0xC0: there
// the three bools stand side by side at 0x15 to 0x17, ours at 0x12, 0x13 and 0x1B. Left: the copies of the second place, the store isInside = true
// before the test of time (a jump of its own in the original), and the order of the squares of edge. The result of the first test in a
// variable, which the test of the segment uses again, gave the order of the blocks.
// Chooses the contact of a corner from all intersections of the edges that end there: the polygon that it reached first. The name is
// that of the Midtown Madness 2 linker map (phBoundPolygonal::DoEndPtSearch), which may have been another function.
// 0x005B8000
void DoEndPtSearch(int vertex, phEdgeIntersection *intersections, int count, phImpact *impact, phImpactContact *&nextContact, int &room,
	bool isA)
{
	float maxTime = datTimeManager::GetSeconds() * 1.5f;
	float invSeconds = datTimeManager::GetInvSeconds();
	Vector3 velocityA;
	FUN_005bdd50(*impact->MatrixA, impact->LastMatrixA, intersections->EndPos, velocityA);
	velocityA.Scale(invSeconds);
	Vector3 velocity;
	FUN_005bdd50(*impact->MatrixB, impact->LastMatrixB, intersections->EndPos, velocity);
	velocity.Scale(invSeconds);
	velocity.Subtract(velocityA);
	if (!isA)
		velocity.Negate();
	phImpactContact *contact = nextContact;
	int best = -1;
	int second = -1;
	float bestTime = FLT_MAX;
	float bestDepth = FLT_MAX;
	float secondTime = FLT_MAX;
	float secondDepth = FLT_MAX;
	int bestEdge = 0;
	bool isFound = false;
	bool isInside = true;
	bool isOpen = false;
	phEdgeIntersection *next = intersections;
	float time;
	for (int i = 0; i < count; i++) {
		if (next->Vertex1 == vertex && !next->Unknown91_0 && !next->IsInterior)
			isOpen = true;
		if (next->Vertex2 == vertex && !next->IsInterior) {
			if (next->Unknown90_5)
				isOpen = true;
			next->Unknown90_3 = true;
			float depth = next->Depth - impact->Tolerance;
			if (next->IsVertex) {
				next->Unknown90_6 = true;
				time = (1.0f - next->Distance) * datTimeManager::GetSeconds() * 0.9f;
			} else if (depth < 0.0f) {
				time = 0.0f;
				next->Unknown90_6 = true;
			} else {
				float speed = velocity.Dot(next->Normal);
				if (speed <= 0.0f) {
					time = FLT_MAX;
					next->Unknown90_6 = false;
				} else {
					time = depth / speed;
					next->Unknown90_6 = time < maxTime;
				}
			}
			int isHit = next->IsVertex || (next->Unknown90_6 && time < bestTime)
				|| (bestTime > maxTime && next->Depth < bestDepth && next->Distance > 0.001f && !isOpen);
			if (isHit) {
				Vector3 end(next->EndPos);
				Vector3 position(next->Position);
				if (!next->IsVertex) {
					Vector3 offset(next->EndPos);
					offset.Subtract(next->Position);
					Vector3 side;
					side.SubtractScaled(offset, next->Normal, offset.Dot(next->Normal));
					position.Add(side);
					const phBoundPolygonal *bound;
					const Matrix34 *matrix;
					if (isA) {
						bound = (const phBoundPolygonal *)impact->BoundB;
						matrix = impact->MatrixB;
					} else {
						bound = (const phBoundPolygonal *)impact->BoundA;
						matrix = impact->MatrixA;
					}
					phSegment segment;
					segment.StartPos.Subtract(position, end);
					segment.StartPos.Scale(2.0f);
					segment.StartPos.Add(end);
					matrix->UnTransform(segment.StartPos);
					matrix->UnTransform(end, segment.EndPos);
					segment.Flag = 0;
					phIntersection hit;
					isHit = bound->Polygons[next->Index].TestSegmentDirected(bound->Vertices, segment, &hit, 2.0f);
				}
				if (isHit) {
					secondTime = bestTime;
					bestTime = time;
					secondDepth = bestDepth;
					isFound = true;
					second = best;
					bestDepth = next->Depth;
					best = i;
					bestEdge = next->IsVertex ? -1 : next->Edge;
					contact->IndexA = vertex;
					contact->Type = phImpactContact::POINT_FACE;
					contact->IndexB = next->Index;
					contact->Normal = next->Normal;
					contact->Depth = next->Depth;
					contact->PartA = -1;
					contact->PartB = -1;
					contact->PositionA.Set(end);
					contact->PositionB.Set(position);
					if (next->IsVertex) {
						isInside = false;
					} else {
						isInside = true;
						if (time > 1e-5f) {
							if (next->Unknown90_6)
								isInside = next->Unknown91_0;
							else if (!next->Unknown91_0)
								isInside = false;
						}
					}
				}
			} else if (((next->Unknown90_6 && time < secondTime)
				|| (secondTime > maxTime && next->Depth < secondDepth && next->Distance > 0.001f && !isOpen))
				&& isFound && next->Index != contact->IndexB) {
				secondTime = time;
				secondDepth = next->Depth;
				second = i;
			}
			next->Unknown68 = time;
		}
		next++;
	}
	if (isFound) {
		if (isOpen) {
			if (!isInside) {
				next = &intersections[best];
				next->NeedsH = true;
			}
		} else {
			bool isBetween = false;
			next = intersections;
			for (int j = 0; j < count; j++, next++) {
				if (next->IsInterior)
					continue;
				Vector3 edge;
				if (next->Vertex2 == vertex) {
					if (next->Index == contact->IndexB) {
						next->Unknown90_7 = true;
						continue;
					}
					if (j == best || (!next->IsVertex && next->Edge == bestEdge))
						continue;
					edge.Subtract(next->EndPos, next->StartPos);
				} else if (next->Vertex1 == vertex && intersections[best].IsVertex) {
					if (next->Index == contact->IndexB) {
						next->Unknown90_7 = true;
						continue;
					}
					if (j == best)
						continue;
					edge.Subtract(next->StartPos, next->EndPos);
				} else {
					continue;
				}
				time = edge.Dot(contact->Normal);
				if (Square(time) > (edge.x * edge.x + edge.y * edge.y + edge.z * edge.z) * CosineFactor) {
					if (time < 0.0f)
						next->Unknown90_7 = true;
					else if (time > 0.0f)
						isBetween = true;
				}
			}
			if (isBetween && second != -1) {
				next = &intersections[second];
				next->NeedsH = true;
			}
			if (!isA) {
				contact->Type = phImpactContact::FACE_POINT;
				Swap(contact->IndexA, contact->IndexB);
				Swap(contact->PartA, contact->PartB);
				Swap(contact->PositionA, contact->PositionB);
				contact->Normal.Negate();
			}
			room--;
			nextContact++;
		}
	}
}

// Limit reached. 1,479 of 1,495 instructions, frame 0xFC, in the original 0x100. It needs the BODIES of FindSlideEdge (0x005B48B0) and DoEndPtSearch
// (0x005B8000) before it in the same file: with their prototypes only, contact and room stay in memory. The choice of the bound is one chain of
// else if, and the original leaves it without a contact if room != maxRoom. Left: the original does not jump over the test of count when neither bound
// has edges, so that it also keeps the first zeros of the matrices; it keeps the address of contact->Normal in ebp in the last loop; the
// flags of the next intersection are loaded before the branch in the two loops over pairs.
// 0x005B8800
bool phBoundPolygonal::FindImpacts(const phBoundPolygonal *boundB, const Vector3 &offset, const Matrix34 *matrixA,
	const Matrix34 *lastMatrixA, const Matrix34 *matrixB, const Matrix34 *lastMatrixB, int countA, int countB, phImpact *impact) const
{
	float maxTime = datTimeManager::GetSeconds() * 1.5f;
	int maxRoom = phImpact::MaxContacts - impact->NumOldContacts;
	int room = maxRoom;
	phImpactContact *contact = &impact->Contacts[impact->NumOldContacts];
	float invSeconds = datTimeManager::GetInvSeconds();
	MakeBsInside(IntersectionsA, countA);
	MakeBsInside(IntersectionsB, countB);
	int numEdgesA = 0;
	int numEdgesB = 0;
	int i;
	for (i = 0; i < countA; i++) {
		if (!IntersectionsA[i].IsVertex && !IntersectionsA[i].IsInterior)
			numEdgesA++;
		if (!IntersectionsA[i].Unknown90_3 && room > 0)
			DoEndPtSearch(IntersectionsA[i].Vertex2, IntersectionsA, countA, impact, contact, room, true);
	}
	for (i = 0; i < countB; i++) {
		if (!IntersectionsB[i].IsVertex)
			numEdgesB++;
		if (!IntersectionsB[i].Unknown90_3 && !IntersectionsB[i].Unknown90_5 && room > 0)
			DoEndPtSearch(IntersectionsB[i].Vertex2, IntersectionsB, countB, impact, contact, room, false);
	}

	// Two intersections of one edge share these.
	phEdgeIntersection *intersection = IntersectionsA;
	phEdgeIntersection *next;
	for (i = 0; i < countA - 1; i++) {
		next = intersection + 1;
		if (intersection->Edge == next->Edge) {
			if (intersection->Unknown90_7)
				next->Unknown90_7 = true;
			else if (next->Unknown90_7)
				intersection->Unknown90_7 = true;
			next->Unknown68 = intersection->Unknown68 = ::Min(intersection->Unknown68, next->Unknown68);
			next++;
			i++;
		}
		intersection = next;
	}
	intersection = IntersectionsB;
	for (i = 0; i < countB - 1; i++) {
		next = intersection + 1;
		if (intersection->Edge == next->Edge) {
			if (intersection->Unknown90_7)
				next->Unknown90_7 = true;
			else if (next->Unknown90_7)
				intersection->Unknown90_7 = true;
			next->Unknown68 = intersection->Unknown68 = ::Min(intersection->Unknown68, next->Unknown68);
			next++;
			i++;
		}
		intersection = next;
	}

	Vector3 positionA;
	Vector3 positionB;
	Vector3 normal;
	Vector3 middle;
	float distance;
	float time;
	int indexA;
	int indexB;
	if (numEdgesA && numEdgesB) {
		Vector3 movement;
		FUN_0060f2b0(*matrixA, *lastMatrixA, *lastMatrixB, offset, movement);
		phEdgeIntersection *b = IntersectionsB;
		phEdgeIntersection *a;
		bool isPairB;
		for (indexB = 0; indexB < countB; GetNextEdgeIsect(indexB, b, isPairB)) {
			if (b->IsVertex) {
				isPairB = false;
				continue;
			}
			isPairB = indexB < countB - 1 && b->Edge == b[1].Edge;
			a = IntersectionsA;
			Vector3 directionB;
			directionB.Subtract(b->EndPos, b->StartPos);
			float lengthB2 = directionB.Mag2();
			bool isPairA;
			for (indexA = 0; indexA < countA; GetNextEdgeIsect(indexA, a, isPairA)) {
				if (a->IsVertex) {
					isPairA = false;
					continue;
				}
				isPairA = indexA < countA - 1 && a->Edge == a[1].Edge;
				if ((b->IsInterior || b->Unknown90_7) && (a->IsInterior || a->Unknown90_7))
					continue;
				Vector3 directionA;
				directionA.Subtract(a->EndPos, a->StartPos);
				bool isHit;
				FUN_005bd9d0(a->StartPos, a->EndPos, directionA, b->StartPos, b->EndPos, directionB, normal, positionA, positionB, &distance,
					&isHit);
				if (!isHit && !FUN_00610aa0(a->StartPos, a->EndPos, directionA, b->StartPos, b->EndPos, directionB, movement, &positionA,
					&positionB, &distance))
					continue;
				float limit = CosineFactor + 0.001f;
				bool isOutside;
				if (distance != 0.0f) {
					float cosine = ((const phBoundPolygonal *)b->EdgeBound)->GetEdgeCosine(b->Edge);
					if (normal.Dot(b->EdgeNormal) > limit - cosine) {
						isOutside = false;
					} else {
						cosine = ((const phBoundPolygonal *)a->EdgeBound)->GetEdgeCosine(a->Edge);
						if (!(normal.Dot(a->EdgeNormal) < cosine - limit))
							isOutside = true;
						else
							isOutside = false;
					}
				} else {
					float dotB = normal.Dot(b->EdgeNormal);
					float dotA = normal.Dot(a->EdgeNormal);
					float cosineB = ((const phBoundPolygonal *)b->EdgeBound)->GetEdgeCosine(b->Edge) - limit;
					float cosineA = ((const phBoundPolygonal *)a->EdgeBound)->GetEdgeCosine(a->Edge) - limit;
					if (-cosineB > dotB && dotA > cosineA) {
						isOutside = true;
					} else if (dotB > cosineB && -cosineA > dotA) {
						normal.Negate();
						isOutside = true;
					} else {
						isOutside = false;
					}
				}
				float distance2 = distance * distance;
				Vector3 cross;
				cross.Cross(directionB, directionA);
				float cross2 = cross.Mag2();
				bool isParallel = distance2 * lengthB2 > cross2 || directionA.Mag2() * distance2 > cross2;
				if (distance != 0.0f) {
					Vector3 velocity;
					FUN_005bdd50(*matrixA, *lastMatrixA, positionA, velocity);
					Vector3 velocityB;
					FUN_005bdd50(*matrixB, *lastMatrixB, positionB, velocityB);
					velocity.Subtract(velocityB);
					velocity.Scale(invSeconds);
					float speed = velocity.Dot(normal);
					if (speed <= 0.0f) {
						time = FLT_MAX;
					} else {
						time = distance - impact->Tolerance;
						if (time < 0.0f)
							time = 0.0f;
						else
							time /= speed;
					}
				} else {
					time = 0.0f;
				}
				middle.Average(positionA, positionB);
				bool isSoon;
				if (time < maxTime) {
					isSoon = true;
					ResetVertNeedsH(a, b, isPairA, isPairB);
				} else {
					isSoon = false;
					ResetVertNeedsH(a, b, isPairA, isPairB, distance);
				}
				CheckSaveEdgeEdge(a, indexB, isSoon, isParallel, middle, positionA, positionB, normal, distance, distance2, isOutside, time,
					maxTime);
				if (isPairA)
					CheckSaveEdgeEdge(a + 1, indexB, isSoon, isParallel, middle, positionA, positionB, normal, distance, distance2, isOutside,
						time, maxTime);
				CheckSaveEdgeEdge(b, indexA, isSoon, isParallel, middle, positionB, positionA, normal, distance, distance2, isOutside, time,
					maxTime);
				if (isPairB)
					CheckSaveEdgeEdge(b + 1, indexA, isSoon, isParallel, middle, positionB, positionA, normal, distance, distance2, isOutside,
						time, maxTime);
			}
		}

		int numContacts = phImpact::MaxContacts - room;
		impact->NumContacts = numContacts;
		a = IntersectionsA;
		for (indexA = 0; indexA < countA; a++, indexA++) {
			indexB = a->Unknown6C;
			if (indexB >= 0 && a->Unknown90_2
				&& !(indexA > 0 && a[-1].Edge == a->Edge && a[-1].Unknown6C == indexB)) {
				const phEdgeIntersection &otherB = IntersectionsB[indexB];
				if (!otherB.Unknown90_7) {
					a->Unknown91_0 = true;
					if (room > 0) {
						contact->Type = phImpactContact::EDGE_EDGE;
						contact->PartA = -1;
						contact->PartB = -1;
						contact->IndexA = a->Edge;
						contact->IndexB = otherB.Edge;
						contact->PositionA.Set(a->Position);
						contact->PositionB.Subtract(a->Unknown74, a->Position);
						contact->PositionB.Scale(2.0f);
						contact->PositionB.Add(a->Position);
						contact->Normal.Negate(a->Unknown80);
						contact->Depth = a->Unknown8C;
						impact->ContactAdded();
						int numRemoved = RemoveVertexContacts(impact, numContacts, a->Edge, otherB.Edge);
						room += numRemoved - 1;
						contact += 1 - numRemoved;
						numContacts -= numRemoved;
					}
				}
			}
		}
		b = IntersectionsB;
		for (indexB = 0; indexB < countB; b++, indexB++) {
			indexA = b->Unknown6C;
			bool isSecond = indexB > 0 && b[-1].Edge == b->Edge;
			if (indexA >= 0 && b->Unknown90_2 && !(isSecond && b[-1].Unknown6C == indexA)) {
				const phEdgeIntersection *otherA = &IntersectionsA[indexA];
				if (!otherA->Unknown90_7) {
					b->Unknown91_0 = true;
					int first = isSecond ? indexB - 1 : indexB;
					if (otherA->Unknown6C != first && !(indexA < countA - 1 && otherA[1].Edge == otherA->Edge && otherA[1].Unknown6C == first) && room > 0) {
						contact->Type = phImpactContact::EDGE_EDGE;
						contact->PartA = -1;
						contact->PartB = -1;
						contact->IndexA = otherA->Edge;
						contact->IndexB = b->Edge;
						contact->PositionA.Subtract(b->Unknown74, b->Position);
						contact->PositionA.Add(b->Unknown74);
						contact->PositionB.Set(b->Position);
						contact->Normal.Negate(b->Unknown80);
						contact->Depth = b->Unknown8C;
						impact->ContactAdded();
						int numRemoved = RemoveVertexContacts(impact, numContacts, otherA->Edge, b->Edge);
						room += numRemoved - 1;
						contact += 1 - numRemoved;
						numContacts -= numRemoved;
					}
				}
			}
		}
	}

	// The edges of one of the bounds that slide over an edge of the other.
	const Matrix34 *matrix = 0;
	const Matrix34 *lastMatrix = 0;
	const Matrix34 *otherMatrix = 0;
	const Matrix34 *lastOtherMatrix = 0;
	bool isA = false;
	int count;
	phEdgeIntersection *intersections;
	if (numEdgesA == 0) {
		if (numEdgesB == 0) {
			count = 0;
			intersections = IntersectionsB;
		} else {
			count = countB;
			lastOtherMatrix = lastMatrixA;
			otherMatrix = matrixA;
			matrix = matrixB;
			lastMatrix = lastMatrixB;
			isA = false;
			intersections = IntersectionsB;
		}
	} else if (numEdgesB == 0) {
		count = countA;
		lastOtherMatrix = lastMatrixB;
		matrix = matrixA;
		lastMatrix = lastMatrixA;
		otherMatrix = matrixB;
		intersections = IntersectionsA;
		isA = true;
	} else if (room != maxRoom) {
		count = 0;
		intersections = IntersectionsA;
	} else if (numEdgesA <= numEdgesB) {
		count = countB;
		lastOtherMatrix = lastMatrixA;
		otherMatrix = matrixA;
		matrix = matrixB;
		lastMatrix = lastMatrixB;
		isA = false;
		intersections = IntersectionsB;
	} else {
		count = countA;
		lastOtherMatrix = lastMatrixB;
		matrix = matrixA;
		lastMatrix = lastMatrixA;
		otherMatrix = matrixB;
		intersections = IntersectionsA;
		isA = true;
	}
	if (count) {
		Matrix34 inverse;
		inverse.FastInverse(*otherMatrix);
		bool isPair;
		intersection = intersections;
		for (int index = 0; index < count; GetNextEdgeIsect(index, intersection, isPair)) {
			if (intersection->IsVertex || intersection->IsInterior) {
				isPair = false;
				continue;
			}
			isPair = index < count - 1 && intersection->Edge == intersection[1].Edge;
			if (intersection->Unknown90_7)
				continue;
			Vector3 direction;
			direction.Subtract(intersection->EndPos, intersection->StartPos);
			direction.Normalize();
			Vector3 velocity;
			FUN_005bdd50(*matrix, *lastMatrix, intersection->Position, velocity);
			Vector3 otherVelocity;
			FUN_005bdd50(*otherMatrix, *lastOtherMatrix, intersection->Position, otherVelocity);
			velocity.Subtract(otherVelocity);
			velocity.Scale(invSeconds);
			int edge = -1;
			bool isOnWay;
			if (FindSlideEdge(intersection, velocity, impact->Tolerance, *otherMatrix, inverse, direction, normal, middle, &distance, &edge,
				&isOnWay)) {
				intersection->Unknown91_0 = true;
				if (room > 0) {
					contact->Type = phImpactContact::EDGE_EDGE;
					if (isA) {
						contact->IndexA = intersection->Edge;
						contact->IndexB = edge;
						contact->Normal = normal;
					} else {
						contact->IndexA = edge;
						contact->IndexB = intersection->Edge;
						contact->Normal.Negate(normal);
					}
					contact->PartA = -1;
					contact->PartB = -1;
					contact->PositionB.Scale(normal, distance * 0.5f);
					contact->PositionA.Subtract(middle, contact->PositionB);
					contact->PositionB.Add(middle);
					contact->Depth = distance;
					contact++;
					room--;
				}
			}
			if (isOnWay)
				ResetVertNeedsH(intersection, 0, isPair, false);
			else
				ResetVertNeedsH(intersection, 0, isPair, false, distance);
			if (isPair) {
				FUN_005bdd50(*matrix, *lastMatrix, intersection[1].Position, velocity);
				FUN_005bdd50(*otherMatrix, *lastOtherMatrix, intersection[1].Position, otherVelocity);
				velocity.Subtract(otherVelocity);
				velocity.Scale(invSeconds);
				int nextEdge;
				if (FindSlideEdge(intersection + 1, velocity, impact->Tolerance, *otherMatrix, inverse, direction, normal, middle, &distance,
					&nextEdge, &isOnWay)) {
					intersection->Unknown91_0 = true;
					if (nextEdge != edge && room > 0) {
						contact->Type = phImpactContact::EDGE_EDGE;
						if (isA) {
							contact->IndexA = intersection->Edge;
							contact->IndexB = nextEdge;
							contact->Normal = normal;
						} else {
							contact->IndexA = nextEdge;
							contact->IndexB = intersection->Edge;
							contact->Normal.Negate(normal);
						}
						contact->PartA = -1;
						contact->PartB = -1;
						contact->PositionB.Scale(normal, distance * 0.5f);
						contact->PositionA.Subtract(middle, contact->PositionB);
						contact->PositionB.Add(middle);
						contact->Depth = distance;
						contact++;
						room--;
					}
				}
				if (isOnWay)
					ResetVertNeedsH(intersection, 0, isPair, false);
				else
					ResetVertNeedsH(intersection, 0, isPair, false, distance);
			}
		}
	}

	for (i = 0; i < countA; i++) {
		if (IntersectionsA[i].NeedsH && !IntersectionsA[i].Unknown90_7 && !IntersectionsA[i].Unknown91_0 && room > 0)
			AddVertexContact(&IntersectionsA[i], contact, room, true);
	}
	for (i = 0; i < countB; i++) {
		if (IntersectionsB[i].NeedsH && !IntersectionsB[i].Unknown90_7 && !IntersectionsB[i].Unknown91_0 && room > 0)
			AddVertexContact(&IntersectionsB[i], contact, room, false);
	}
	impact->NumContacts = phImpact::MaxContacts - room;
	return impact->NumContacts > impact->NumOldContacts;
}

// Limit reached. 1,977 of 1,981 instructions, frame 0x210, in the original 0x208. The flow follows the original; open are the order of products and registers
// in many blocks, the loop that adds center to the two ends (not unrolled in the original) and the shared address of Vertices/Edges[index].
// All vectors at the top of the function make the frame larger (0x22C). Local names are ours.
// 0x005BA080
bool phBoundPolygonal::TestImpactHotdog(phImpact *impact)
{
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &matrixA = *impact->MatrixA;
	Vector3 worldOffset(matrixB.d);
	worldOffset.Subtract(matrixA.d);
	Vector3 worldMovement;
	FUN_0060f2b0(matrixA, impact->LastMatrixA, impact->LastMatrixB, worldOffset, worldMovement);
	const phBoundHotdog *boundB = (const phBoundHotdog *)impact->BoundB;
	if (boundB->IsOffset) {
		Vector3 boundOffset;
		boundOffset.Dot3x3(boundB->Offset, matrixB);
		worldOffset.Add(boundOffset);
	}
	Vector3 center;
	center.Dot3x3Transpose(worldOffset, matrixA);
	Vector3 axes[2];
	axes[1].Dot3x3Transpose(matrixB.b, matrixA);
	axes[0].Negate(axes[1]);
	float halfLength = boundB->GetLength() * 0.5f;
	Vector3 ends[2];
	ends[0].Scale(axes[0], halfLength);
	ends[1].Negate(ends[0]);
	int i;
	for (i = 0; i < 2; i++) {
		ends[i].x += center.x;
		ends[i].y += center.y;
		ends[i].z += center.z;
	}

	// The box around this bound.
	float radius = boundB->GetHotdogRadius();
	for (i = 0; i < 3; i++) {
		float max, min;
		if (ends[0][i] > ends[1][i]) {
			max = ends[0][i];
			min = ends[1][i];
		} else {
			max = ends[1][i];
			min = ends[0][i];
		}
		if (min - radius > Max[i] || max + radius < Min[i])
			return false;
	}
	Vector3 offset;
	Vector3 point;
	Vector3 direction;
	Vector3 halfSize;
	{
		Vector3 boxCenter;
		boxCenter.Average(Max, Min);
		halfSize.Subtract(Max, boxCenter);
		direction.Subtract(ends[0], boxCenter);
		point.Subtract(ends[1], boxCenter);
	}
	if (FUN_005b3fc0(direction.x, direction.y, point.x, point.y, radius, halfSize.x, halfSize.y)
		|| FUN_005b3fc0(direction.y, direction.z, point.y, point.z, radius, halfSize.y, halfSize.z)
		|| FUN_005b3fc0(direction.x, direction.z, point.x, point.z, radius, halfSize.x, halfSize.z))
		return false;
	point.Subtract(direction);
	if (FUN_005b4080(point, direction, halfSize, radius))
		return false;
	Vector3 movement;
	movement.Dot3x3Transpose(worldMovement, matrixA);

	bool isHit[2] = { false, false };
	Vector3 position(ORIGIN);
	Vector3 normal(ORIGIN);
	Vector3 hitPosition;
	Vector3 end;
	float distance;
	float depth = 0.0f;
	int index = -1;
	bool isFull = false;
	phSegment segment;

	// The corners of this bound in the hotdog.
	int count = Unknown58 ? NumListVertices : NumVertices;
	for (i = 0; i < count; i++) {
		int vertex = Unknown58 ? ListVertices[i] : i;
		matrixA.Transform(Vertices[vertex], offset);
		point.Add(offset, worldMovement);
		Vector3 segmentEnd;
		matrixB.UnTransform(offset, segmentEnd);
		matrixB.UnTransform(point);
		segment.Set(point, segmentEnd);
		phIntersection hit;
		if (boundB->TestSegment(&segment, &hit, 2.0f)) {
			depth = hit.Depth;
			normal.Dot3x3(hit.Normal, matrixB);
			matrixB.Transform(hit.Position, hitPosition);
			position.Set(offset);
			index = hit.Index;
			int redundancy;
			if (hit.Index == 2) {
				end.Set(matrixB.d);
				if (boundB->IsOffset) {
					Vector3 boundOffset;
					boundOffset.Dot3x3(boundB->Offset, matrixB);
					end.Add(boundOffset);
				}
				redundancy = 2;
			} else {
				redundancy = 1;
			}
			isFull = impact->AddContact(1, redundancy, position, hitPosition, normal, hit.Depth, phImpactContact::POINT_FACE, vertex, hit.Index,
				false, end, matrixB.b);
		}
	}

	// The ends of the hotdog in the polygons of this bound.
	Vector3 lastEnds[2];
	const Matrix34 &lastMatrixA = impact->LastMatrixA;
	const Matrix34 &lastMatrixB = impact->LastMatrixB;
	offset.Dot3x3Transpose(lastMatrixB.b, lastMatrixA);
	lastEnds[0].Scale(offset, -halfLength);
	lastEnds[1].Negate(lastEnds[0]);
	offset.Subtract(center, movement);
	lastEnds[0].Add(offset);
	lastEnds[1].Add(offset);
	Vector3 vertices[4];
	count = Unknown58 ? NumListPolygons : NumPolygons;
	for (i = 0; i < count && !isFull; i++) {
		int poly = Unknown58 ? ListPolygons[i] : i;
		const phPolygon &polygon = Polygons[poly];
		int numVertices = polygon.GetNumVertices();
		int j;
		for (j = 0; j < numVertices; j++)
			vertices[j].Set(Vertices[polygon.GetVertexIndex(j)]);
		Vector3 polygonNormal(polygon.Normal);
		for (j = 0; j < 2 && !isFull; j++) {
			if (!(polygonNormal.Dot(axes[j]) <= 0.1f))
				continue;
			end.Set(ends[j]);
			float sphereRadius = boundB->GetHotdogRadius();
			int type = FUN_0060db90(end, sphereRadius, vertices, numVertices, polygonNormal, hitPosition, position, &index, normal, &depth);
			if (type == 2) {
				normal.Negate();
				index = poly;
				type = phImpactContact::FACE_POINT;
			} else if (type != 0 && type != 1) {
				if (!(polygonNormal.Dot(movement) < 0.0f))
					continue;
				segment.Set(lastEnds[j], end);
				phIntersection hit;
				if (!Polygons[poly].TestSegmentDirected(Vertices, segment, &hit, 2.0f))
					continue;
				hitPosition.Set(end);
				hitPosition.SubtractScaled(polygonNormal, boundB->GetHotdogRadius());
				offset.Subtract(vertices[0], hitPosition);
				depth = polygonNormal.Dot(offset);
				position.AddScaled(hitPosition, polygonNormal, depth);
				normal.Negate(polygonNormal);
				index = poly;
				type = phImpactContact::FACE_POINT;
			} else {
				normal.Negate();
				offset.Subtract(hitPosition, end);
				if (offset.Dot(axes[j]) < 0.0f)
					continue;
				if (type == 0) {
					index = Polygons[poly].Vertices[index];
					type = phImpactContact::POINT_FACE;
				} else {
					index = Polygons[poly].Edges[index];
					Vector3 buffer;
					Vector3 edgeNormal(GetEdgeNormal(index, buffer));
					float dot = -edgeNormal.Dot(normal);
					if (GetEdgeCosine(index) - CosineFactor > dot)
						continue;
					type = phImpactContact::EDGE_EDGE;
				}
			}
			isFull = impact->AddContact(0, 1, position, hitPosition, normal, depth, type, index, j, true, ORIGIN, ORIGIN);
			isHit[j] = true;
		}
	}

	// The shaft of the hotdog and the edges of this bound.
	bool isFound = false;
	Vector3 shaftPosition(ORIGIN);
	count = Unknown58 ? NumListEdges : NumEdges;
	for (i = 0; i < count && !isFull; i++) {
		int edge = Unknown58 ? ListEdges[i] : i;
		const phPolyPair &pair = Edges[edge];
		vertices[0].Set(Vertices[pair.Vertex1]);
		vertices[1].Set(Vertices[pair.Vertex2]);
		Vector3 edgeDirection;
		edgeDirection.Subtract(vertices[1], vertices[0]);
		normal.Cross(axes[1], edgeDirection);
		distance = normal.Mag2();
		bool isSide = false;
		int part;
		int type;
		if (distance > 1e-6f) {
			if (normal.Dot(movement) < 0.0f)
				normal.Negate();
			normal.Scale(1.0f / sqrtf(distance));
			Vector3 sideStart;
			sideStart.Scale(normal, boundB->GetHotdogRadius());
			Vector3 sideEnd;
			sideEnd.Add(ends[1], sideStart);
			sideStart.Add(ends[0]);
			Vector3 sideDirection;
			sideDirection.Subtract(sideEnd, sideStart);
			if (FUN_00610aa0(vertices[0], vertices[1], edgeDirection, sideStart, sideEnd, sideDirection, movement, &position, &hitPosition,
				&depth)) {
				type = phImpactContact::EDGE_EDGE;
				index = edge;
				part = 1;
				isSide = true;
				isFound = true;
				shaftPosition.SubtractScaled(hitPosition, normal, boundB->GetHotdogRadius());
			}
		}
		if (!isSide) {
			float shaftRadius = boundB->GetHotdogRadius();
			type = FindImpactEdgeToShaft(ends[0], ends[1], vertices[0], vertices[1], shaftRadius, &index, &normal, &depth, &shaftPosition,
				&distance);
			if (type == 3 || type == 4)
				continue;
			normal.Negate();
			hitPosition.AddScaled(shaftPosition, normal, boundB->GetHotdogRadius());
			if (type == 0) {
				if (index == 1)
					index = pair.Vertex1;
				else
					index = pair.Vertex2;
				type = phImpactContact::POINT_FACE;
				float otherDepth = boundB->GetHotdogRadius() * 2.0f - depth;
				float speed = normal.Dot(movement);
				if (speed * -1.5f > otherDepth) {
					depth = otherDepth;
					hitPosition.SubtractScaled(normal, boundB->GetHotdogRadius() * 2.0f);
					normal.Negate();
				}
				if (normal.Dot(Vertices[index]) > 0.0f)
					continue;
			} else {
				index = edge;
				type = phImpactContact::EDGE_EDGE;
				Vector3 buffer;
				Vector3 edgeNormal(GetEdgeNormal(index, buffer));
				if (edgeNormal.Dot(normal) > 0.0f) {
					depth = boundB->GetHotdogRadius() * 2.0f - depth;
					hitPosition.SubtractScaled(normal, boundB->GetHotdogRadius() * 2.0f);
					normal.Negate();
				}
				Vector3 otherBuffer;
				edgeNormal.Set(GetEdgeNormal(index, otherBuffer));
				if (edgeNormal.Dot(normal) > 0.0f)
					continue;
				float dot = -edgeNormal.Dot(normal);
				if (GetEdgeCosine(index) - CosineFactor > dot)
					continue;
			}
			position.SubtractScaled(hitPosition, normal, depth);
			part = 0;
		}
		isFull = impact->AddContact(part, 2, position, hitPosition, normal, depth, type, index, 2, true, center, axes[0]);
		Vector3 fromEnd;
		fromEnd.Subtract(shaftPosition, ends[0]);
		if (fromEnd.Mag2() > halfLength * halfLength)
			isHit[1] = true;
		else
			isHit[0] = true;
	}

	// The axis of the hotdog through the polygons of this bound.
	if (!isFound && !isFull) {
		phIntersection hits[2];
		segment.Set(ends[0], ends[1], 1);
		int numHits = phBoundPolygonal::FindIntersections(&segment, &hits[0], &hits[1]);
		if (numHits > 0) {
			int edge = 0;
			direction.Subtract(ends[1], ends[0]);
			for (i = 0; i < numHits && !isFull; i++) {
				const phPolygon &polygon = Polygons[hits[i].Index];
				float minDistance = FLT_MAX;
				float maxDepth = 0.0f;
				bool isAny = false;
				bool isAhead = false;
				int numVertices = polygon.GetNumVertices();
				for (int j = 0; j < numVertices; j++) {
					const phPolyPair &pair = Edges[polygon.Edges[j]];
					point.Set(Vertices[pair.Vertex1]);
					offset.Subtract(Vertices[pair.Vertex2], point);
					float t1, t2;
					if (!FUN_006114c0(point, offset, ends[0], direction, &t1, &t2))
						continue;
					point.AddScaled(offset, t1);
					offset.AddScaled(ends[0], direction, t2);
					offset.Subtract(point);
					distance = offset.Mag2();
					if (distance > 0.0f) {
						distance = sqrtf(distance);
						float scale = 1.0f / distance;
					offset.Scale(scale);
						depth = offset.Dot(movement);
						bool isMoving;
						if (depth * 1.5f > distance) {
							isMoving = true;
							if (isAhead && !(depth > maxDepth))
								continue;
							maxDepth = depth;
							minDistance = distance;
						} else {
							isMoving = false;
							if ((t2 > 0.5f ? isHit[1] : isHit[0]) || isAhead || !(distance < minDistance))
								continue;
							minDistance = distance;
						}
						edge = polygon.Edges[j];
						normal.Set(offset);
						position.Set(point);
						isAny = true;
						if (isMoving)
							isAhead = true;
					}
				}
				if (isAny) {
					int type;
					int redundancy;
					bool isFace = false;
					if (!isAhead) {
						int side = direction.Dot(polygon.Normal) > 0.0f ? 0 : 1;
						offset.Subtract(ends[side], Vertices[polygon.GetVertexIndex(0)]);
						depth = -offset.DotProduct(polygon.Normal);
						if (depth < minDistance) {
							minDistance = depth > 0.0f ? depth : 0.0f;
							position.SubtractScaled(ends[side], polygon.Normal, depth);
							normal.Negate(polygon.Normal);
							type = phImpactContact::FACE_POINT;
							redundancy = 1;
							isFace = true;
							index = hits[i].Index;
						}
					}
					if (!isFace) {
						end.Set(center);
						type = phImpactContact::EDGE_EDGE;
						redundancy = 2;
						index = edge;
					}
					depth = minDistance + boundB->GetHotdogRadius();
					hitPosition.AddScaled(position, normal, depth);
					isFull = impact->AddContact(0, redundancy, position, hitPosition, normal, depth, type, index, 2, true, end, direction);
				}
			}
		}
	}
	impact->RemoveOpposite(worldMovement);
	return impact->NumContacts > impact->NumOldContacts;
}
