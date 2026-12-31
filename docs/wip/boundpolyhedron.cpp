// Near matches for src/age/ph/boundpolyhedron.cpp.
#include "ph/bound.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/polygon.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"

// 0x005B6380: retail loads Normal.x and multiplies with the x of the vertex, ours is the other way round. 10 variants.
float phBoundPolygonal::GetVolume() const
{
	float volume = 0.0f;
	for (int i = 0; i < NumPolygons; i++) {
		const phPolygon &polygon = Polygons[i];
		volume += Vertices[polygon.GetVertexIndex(0)].Dot(polygon.Normal) * polygon.Area;
	}
	return volume * (1.0f / 3.0f);
}

// How far a point moved, from the matrices of the last frame and of this one. The point is in the world, in this frame.
// 0x005BDD50: retail adds the products of the last three sums in the order y, z, x, ours z, y, x. 10 variants.
void FUN_005bdd50(const Matrix34 &last, const Matrix34 &matrix, const Vector3 &point, Vector3 &moved)
{
	Vector3 local;
	last.UnTransform(point, local);
	Matrix34 difference;
	difference.Subtract(last, matrix);
	moved.Dot(local, difference);
}

// 0x005BDF30: the registers and offsets differ: retail sets the two flags of the last intersection directly in memory. 10 variants.
void MakeBsInside(phEdgeIntersection *intersections, int count)
{
	for (int i = 0; i < count; i++) {
		phEdgeIntersection &intersection = intersections[i];
		intersection.Unknown90_3 = false;
		intersection.NeedsH = false;
		intersection.Unknown90_5 = false;
		intersection.Unknown90_6 = false;
		intersection.Unknown90_7 = false;
		intersection.Unknown91_0 = false;
		intersection.Unknown68 = FLT_MAX;
		intersection.Unknown6C = -1;
		if (intersection.IsInterior) {
			intersection.Unknown90_3 = true;
		} else {
			if (!intersection.IsFront) {
				intersection.IsFront = true;
				Swap(intersection.Vertex1, intersection.Vertex2);
				Swap(intersection.StartPos, intersection.EndPos);
				intersection.Distance = 1.0f - intersection.Distance;
			}
			if (i > 0) {
				phEdgeIntersection &last = intersections[i - 1];
				if (last.Edge == intersection.Edge && last.Vertex2 == intersection.Vertex1) {
					if (1.03f - last.Distance < intersection.Distance) {
						last.Unknown90_7 = true;
						last.Unknown91_0 = true;
						intersection.Unknown90_7 = true;
						intersection.Unknown91_0 = true;
					} else {
						last.Unknown90_5 = true;
						intersection.Unknown90_5 = true;
					}
				}
			}
		}
	}
}

// 0x005B41E0, 10 variants: useLast goes through dl instead of cl, and with it a push and a load change places.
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
	bool useLast = impact->Unknown08;
	const Matrix34 *lastA = &impact->LastMatrixA;
	const Matrix34 *lastB = &impact->LastMatrixB;
	TestBoundPolyPolyUseDotSmall(other, matrixA, lastA, matrixB, lastB, impact->Tolerance, IntersectionsA,
		&countA, distanceA, &axisA, useLast);
	other->TestBoundPolyPolyUseDotSmall(this, matrixB, lastB, matrixA, lastA, impact->Tolerance,
		IntersectionsB, &countB, distanceB, &axisB, useLast);
	return countA + countB > 0;
}

// Removes the contacts of the corners of two edges that touch, if the edge normal and the edge go to different sides. Returns how many.
// 0x005B5F50, 10 variants: the original keeps worldNormal in memory (frame 0x40), ours leaves it on the FPU stack (frame 0x34).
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

// Returns the distance to the plane if the point is above the polygon, else the one to an edge, with the direction from there.
// 0x005B7230: retail counts the corners again for the second loop and subtracts 1 in a step of its own; other offsets. 9 variants.
float phBoundPolygonal::ComputeDistance(const Vector3 &point, int index, Vector3 &normal) const
{
	const phPolygon &polygon = Polygons[index];
	normal.Set(polygon.Normal);
	int last = polygon.GetVertexIndex(0);
	Vector3 offset(point);
	offset.Subtract(Vertices[last]);
	float distance = offset.Dot(normal);
	for (int i = polygon.GetNumVertices() - 1; i >= 0; i--) {
		int vertex = polygon.GetVertexIndex(i);
		Vector3 edge;
		edge.Subtract(Vertices[vertex], Vertices[last]);
		offset.Subtract(point, Vertices[vertex]);
		edge.Cross(offset);
		if (!HasSameSign(edge.Dot(normal), distance)) {
			last = polygon.GetVertexIndex(0);
			float t = 0.0f;
			float min = FLT_MAX;
			for (i = polygon.GetNumVertices() - 1; i >= 0; i--) {
				vertex = polygon.GetVertexIndex(i);
				edge.Subtract(Vertices[vertex], Vertices[last]);
				t = FindTValueSegToPoint(Vertices[vertex], edge, point);
				if (t <= 0.0f) {
					offset.Subtract(point, Vertices[vertex]);
				} else if (t >= 1.0f) {
					offset.Subtract(point, Vertices[last]);
				} else {
					edge.Scale(t);
					edge.Add(Vertices[vertex]);
					offset.Subtract(point, edge);
				}
				t = offset.Mag2();
				if (t < min) {
					min = t;
					normal.Set(offset);
				}
				last = vertex;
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

// 0x005B7620: retail adds the products of the transforms in the order y, z, x and has other offsets. 8 variants.
bool phBoundPolygonal::TestImpactSphere(phImpact *impact)
{
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &matrixA = *impact->MatrixA;
	Vector3 offset(matrixB.d);
	offset.Subtract(matrixA.d);
	const phBound *boundB = impact->BoundB;
	Vector3 center;
	center.Dot3x3Transpose(offset, matrixA);
	if (boundB->IsOffset) {
		Vector3 worldOffset;
		worldOffset.Dot3x3(boundB->Offset, matrixB);
		Vector3 localOffset;
		localOffset.Dot3x3Transpose(worldOffset, matrixA);
		center.Add(localOffset);
	}
	Vector3 worldMovement;
	FUN_0060f2b0(matrixA, impact->LastMatrixA, impact->LastMatrixB, offset, worldMovement);
	Vector3 movement;
	movement.Dot3x3Transpose(worldMovement, matrixA);
	bool isHit = false;
	int numPolygons = !Unknown58 ? NumPolygons : NumListPolygons;
	for (int i = 0; i < numPolygons; i++) {
		int index = i;
		if (Unknown58)
			index = ListPolygons[i];
		int numVertices = Polygons[index].GetNumVertices();
		Vector3 vertices[4];
		for (int j = 0; j < numVertices; j++)
			vertices[j].Set(Vertices[Polygons[index].GetVertexIndex(j)]);
		Vector3 polygonNormal(Polygons[index].Normal);
		float radius = boundB->Radius;
		Vector3 positionA, positionB, normal;
		int part;
		float depth;
		int type;
		int indexA;
		switch (FUN_0060db90(center, radius, vertices, numVertices, polygonNormal, positionB, positionA, &part, normal, &depth)) {
		case 0:
			normal.Negate();
			indexA = Polygons[index].GetVertexIndex(part);
			type = phImpactContact::POINT_FACE;
			break;
		case 1:
			normal.Negate();
			indexA = Polygons[index].Edges[part];
			type = phImpactContact::EDGE_EDGE;
			break;
		case 2:
			normal.Negate();
			indexA = index;
			type = phImpactContact::FACE_POINT;
			break;
		default:
			if (polygonNormal.Dot(movement) >= 0.0f)
				continue;
			Vector3 start;
			start.Subtract(center, movement);
			phSegment segment;
			segment.Set(start, center);
			phIntersection intersection;
			if (!Polygons[index].TestSegmentDirected(Vertices, segment, &intersection, 2.0f))
				continue;
			positionB.Set(center);
			positionB.SubtractScaled(polygonNormal, boundB->Radius);
			Vector3 difference;
			difference.Subtract(vertices[0], positionB);
			depth = difference.Dot(polygonNormal);
			positionA.AddScaled(positionB, polygonNormal, depth);
			normal.Negate(polygonNormal);
			indexA = index;
			type = phImpactContact::FACE_POINT;
		}
		isHit = true;
		if (impact->AddContact(0, 1, positionA, positionB, normal, depth, type, indexA, 0, true, ORIGIN, ORIGIN))
			break;
	}
	impact->RemoveOpposite(worldMovement);
	return isHit;
}
