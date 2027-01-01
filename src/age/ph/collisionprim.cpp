// The file name is ours. Names: see collisionprim.h.
#include "ph/collisionprim.h"
#include "ph/bound.h"
#include "ph/intersection.h"
#include "ph/polygon.h"
#include "vector/geometry.h"

// 0x005BC510
bool phCollisionPrim::SegmentSphereTest(const Vector3 &center, float radius2, const Vector3 &start, const Vector3 &end)
{
	Vector3 toStart;
	toStart.Subtract(start, center);
	Vector3 axis;
	axis.Subtract(end, start);
	float dot = toStart.DotProduct(axis);
	if (dot >= 0.0f)
		return toStart.Mag2() <= radius2;
	float length2 = axis.Mag2();
	if (-dot >= length2) {
		toStart.Subtract(end, center);
		return toStart.Mag2() <= radius2;
	}
	return toStart.Mag2() * length2 - dot * dot <= radius2 * length2;
}

// 0x005BC630
bool phCollisionPrim::SegmentSphereTest(const Vector3 &center, float radius, const phSegment &segment)
{
	Vector3 toStart;
	toStart.Subtract(segment.StartPos, center);
	Vector3 axis;
	axis.Subtract(segment.EndPos, segment.StartPos);
	float dot = toStart.Dot(axis);
	if (dot >= 0.0f)
		return toStart.Mag2() <= radius * radius;
	float length2 = axis.Mag2();
	if (-dot >= length2) {
		Vector3 toEnd;
		toEnd.Subtract(segment.EndPos, center);
		return toEnd.Mag2() <= radius * radius;
	}
	return toStart.Mag2() * length2 - dot * dot <= length2 * radius * radius;
}

// 0x005BC730
bool phCollisionPrim::SegmentSphereTest(float radius2, const Vector3 &start, const Vector3 &end)
{
	Vector3 axis;
	axis.Subtract(end, start);
	float dot = start.Dot(axis);
	if (dot >= 0.0f)
		return start.Mag2() <= radius2;
	float length2 = axis.Mag2();
	if (-dot >= length2)
		return end.Mag2() <= radius2;
	return start.Mag2() * length2 - dot * dot <= radius2 * length2;
}

// 0x005BC840
bool phCollisionPrim::SphereToPolygonal(const Vector3 &center, float radius, const phBoundPolygonal *bound, Vector3 &position, Vector3 &normal,
	float &depth)
{
	bool isHit = false;
	Vector3 offset;
	offset.Subtract(center, bound->Offset);
	float reach = bound->GetRadius() + radius;
	if (offset.Mag2() > reach * reach)
		return false;
	bool useList = bound->Unknown58 != 0;
	int numPolygons = useList ? bound->NumListPolygons : bound->NumPolygons;
	depth = 0.0f;
	for (int i = 0; i < numPolygons; i++) {
		const phPolygon *polygon = useList ? &bound->Polygons[bound->ListPolygons[i]] : &bound->Polygons[i];
		int numVertices = polygon->GetNumVertices();
		Vector3 vertices[4];
		for (int j = 0; j < numVertices; j++)
			vertices[j].Set(bound->Vertices[polygon->GetVertexIndex(j)]);
		Vector3 hitPosition;
		Vector3 hitPolygonPosition;
		int index;
		Vector3 hitNormal;
		float hitDepth;
		if (FUN_0060db90(center, radius, vertices, numVertices, polygon->Normal, hitPosition, hitPolygonPosition, &index, hitNormal,
			&hitDepth) != 3 && fabsf(hitDepth - radius) < fabsf(depth - radius)) {
			depth = hitDepth;
			normal.Set(hitNormal);
			position.Set(hitPolygonPosition);
			isHit = true;
		}
	}
	return isHit;
}
