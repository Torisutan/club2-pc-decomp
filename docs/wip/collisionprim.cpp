// Not exact yet, from src/age/ph/collisionprim.cpp.
#include "ph/collisionprim.h"

// 0x005BC510: 9 variants. All sums of three products are in another order (y, z, x in the original); the rest is the same.
bool phCollisionPrim::SegmentSphereTest(const Vector3 &center, float radius2, const Vector3 &start, const Vector3 &end)
{
	Vector3 toStart;
	toStart.Subtract(start, center);
	Vector3 axis;
	axis.Subtract(end, start);
	float dot = toStart.Dot(axis);
	if (dot >= 0.0f)
		return toStart.Mag2() <= radius2;
	float length2 = axis.Mag2();
	if (-dot >= length2) {
		toStart.Subtract(end, center);
		return toStart.Mag2() <= radius2;
	}
	return toStart.Mag2() * length2 - dot * dot <= radius2 * length2;
}

// 0x005BC1E0: 9 variants. The second and third product with distance take it from memory, the original from the FPU stack.
bool phCollisionPrim::SweptSpherePointTest(const Vector3 &center, const Vector3 &axis, float radius2, const Vector3 &point,
	const Vector3 &normal)
{
	Vector3 toPoint(point);
	toPoint.Subtract(center);
	float distance = toPoint.Dot(axis);
	Vector3 side;
	side.SubtractScaled(toPoint, axis, distance);
	float left2 = radius2 - side.Mag2();
	if (left2 > 0.0f) {
		distance -= sqrtf(left2);
		if (distance > 0.0f) {
			Vector3 hit(center);
			hit.AddScaled(axis, distance);
			toPoint.Subtract(point, hit);
			if (toPoint.Dot(normal) > 0.0f)
				return true;
		}
	}
	return false;
}

// 0x005BC310: 9 variants. Only the order of the three products of side.Mag2() differs.
bool phCollisionPrim::SweptSphereToPoint(const Vector3 &center, const Vector3 &axis, const Vector3 &end, float radius2, const Vector3 &point,
	float &depth, Vector3 &position, Vector3 &normal)
{
	Vector3 toPoint(point);
	toPoint.Subtract(center);
	float distance = toPoint.Dot(axis);
	if (distance > 0.0f) {
		Vector3 side(toPoint);
		side.SubtractScaled(axis, distance);
		float side2 = side.Mag2();
		if (side2 < radius2) {
			Vector3 toEnd(end);
			toEnd.Subtract(point);
			float end2 = toEnd.Mag2();
			float back2 = radius2 - side2;
			float back = back2 > 1e-6f ? sqrtf(back2) : 0.0f;
			if (toEnd.Dot(axis) > 0.0f) {
				float side = end2 - side2;
				if (side > 1e-6f)
					back += sqrtf(side);
			} else {
				if (end2 > radius2)
					return false;
				float side = end2 - side2;
				if (side > 1e-6f)
					back -= sqrtf(side);
			}
			if (back > depth) {
				depth = back;
				position.Set(point);
				toPoint.SubtractScaled(end, axis, back);
				normal.Subtract(toPoint, position);
				normal.Normalize();
				return true;
			}
		}
	}
	return false;
}

// 0x005BCAE0, 10 variants, the right size: it belongs after 0x005BC840 and needs ph/phmath.h and a declaration in collisionprim.h.
// Three of the sums of three products have another order, and the stack slots of edge2 and dot (and of two temporaries) are exchanged.
// Products that are written out come nearer than Vector3::Dot here.
// How far a sphere that has moved along an axis has to go back until it only touches an edge or its ends, if that is more than depth.
// Our name.
// 0x005BCAE0
bool phCollisionPrim::SweptSphereToEdge(const Vector3 &center, const Vector3 &axis, const Vector3 &end, const Vector3 &start,
	const Vector3 &edge, float radius, float length, const Vector3 &polygonNormal, float minCosine, float &depth, Vector3 &position,
	Vector3 &normal)
{
	if (length > 0.0001f) {
		Vector3 direction;
		float edge2 = edge.x * edge.x + edge.y * edge.y + edge.z * edge.z;
		if (edge2 > 0.0f) {
			float dot = axis.x * edge.x + axis.y * edge.y + axis.z * edge.z;
			Vector3 offset(start);
			offset.Subtract(center);
			float det = edge2 * length * length - dot * dot;
			if (fabsf(det) > 1e-6f) {
				float inv = 1.0f / det;
				float edgeDot = offset.x * edge.x + offset.y * edge.y + offset.z * edge.z;
				float b = 2.0f * (dot * edgeDot - (offset.x * axis.x + offset.y * axis.y + offset.z * axis.z) * edge2);
				float c = (offset.x * offset.x + offset.y * offset.y + offset.z * offset.z - radius * radius) * edge2 - edgeDot * edgeDot;
				float t;
				if (FUN_005cec40(b * inv, c * inv, &t, 0, 1e-6f) > 0 && t >= 0.0f && t <= 1.0f) {
					float distance = (1.0f - t) * length;
					if (distance > depth) {
						direction.Set(center);
						direction.AddScaled(axis, t);
						offset.Subtract(start, direction);
						t = -((offset.x * edge.x + offset.y * edge.y + offset.z * edge.z) / edge2);
						if (t >= 0.0f && t <= 1.0f) {
							position.AddScaled(start, edge, t);
							normal.Subtract(direction, position);
							normal.Normalize();
							if (normal.x * polygonNormal.x + normal.y * polygonNormal.y + normal.z * polygonNormal.z > minCosine || axis.x * polygonNormal.x + axis.y * polygonNormal.y + axis.z * polygonNormal.z < 0.0f) {
								depth = distance;
								return true;
							}
							return false;
						}
					}
				}
			}
		}
		direction.Set(axis);
		length = 1.0f / length;
		direction.Scale(length);
		length = radius * radius;
		if (SweptSpherePointTest(center, direction, length, start, edge))
			return SweptSphereToPoint(center, direction, end, length, start, depth, position, normal);
		Vector3 edgeEnd(start);
		edgeEnd.Add(edge);
		Vector3 opposite(edge);
		opposite.Negate();
		if (SweptSpherePointTest(center, direction, length, edgeEnd, opposite))
			return SweptSphereToPoint(center, direction, end, length, edgeEnd, depth, position, normal);
	}
	return false;
}

// 0x005BCED0, 10 variants, 2,736 of 2,720 bytes and 770 of 765 instructions, frame right: it belongs after 0x005BCAE0, which it calls,
// and needs phSegment::Set with a flag as third parameter (0x0046E9B0). Open: the original keeps speed on the FPU stack between its
// tests, this stores it; the order of four loads and stores in the last loop.
// 0x005BCED0
bool phCollisionPrim::HotdogToPolygonal(const Vector3 &center, const Vector3 &axis, float radius, float length,
	const phBoundPolygonal *bound, Vector3 &position, Vector3 &normal, float &depth, bool isSweep)
{
	{
		Vector3 middle(center);
		middle.AddScaled(axis, 0.5f);
		Vector3 fromBound;
		fromBound.Subtract(middle, bound->Offset);
		float reach = length * 0.5f + radius;
		reach += bound->GetRadius();
		if (fromBound.Mag2() > reach * reach)
			return false;
	}
	bool isHit = false;
	Vector3 end(center);
	end.Add(axis);
	const Vector3 *boundVertices = bound->Vertices;
	bool useList = bound->Unknown58 != 0;
	int numPolygons = useList ? bound->NumListPolygons : bound->NumPolygons;
	depth = 0.0f;
	Vector3 direction(0.0f, 0.0f, 0.0f);
	Vector3 offset(0.0f, 0.0f, 0.0f);
	float t = 0.0f;
	Vector3 hitPolygonPosition;
	int index;
	Vector3 hitNormal;
	float hitDepth;
	phSegment segment;
	Vector3 polygonNormal;
	Vector3 edgeNormal;
	Vector3 edgeVector;
	Vector3 hitPosition;
	if (!isSweep) {
		segment.Set(center, end, 1);
		for (int i = 0; i < numPolygons; i++) {
			const phPolygon *polygon = useList ? &bound->Polygons[bound->ListPolygons[i]] : &bound->Polygons[i];
			int numVertices = polygon->GetNumVertices();
			Vector3 vertices[4];
			for (int j = 0; j < numVertices; j++)
				vertices[j].Set(bound->Vertices[polygon->GetVertexIndex(j)]);
			polygonNormal.Set(polygon->Normal);
			if (FUN_0060db90(center, radius, vertices, numVertices, polygonNormal, hitPosition, hitPolygonPosition, &index, hitNormal,
				&hitDepth) != 3 && hitDepth > depth && hitNormal.Dot(axis) >= 0.0f) {
				depth = hitDepth;
				position.Set(hitPolygonPosition);
				normal.Set(hitNormal);
				isHit = true;
			}
			if (FUN_0060db90(end, radius, vertices, numVertices, polygonNormal, hitPosition, hitPolygonPosition, &index, hitNormal,
				&hitDepth) != 3 && hitDepth > depth && hitNormal.Dot(axis) <= 0.0f) {
				depth = hitDepth;
				position.Set(hitPolygonPosition);
				normal.Set(hitNormal);
				isHit = true;
			}
			phIntersection intersection;
			if (polygon->TestSegmentUndirected(boundVertices, segment, &intersection, 2.0f, 2.0f) && intersection.Depth > depth) {
				depth = intersection.Depth;
				position.Set(intersection.Position);
				normal.Set(intersection.Normal);
				isHit = true;
			}
		}
	} else {
		if (length > 0.0f)
			direction.Scale(axis, 1.0f / length);
		for (int i = 0; i < numPolygons; i++) {
			const phPolygon *polygon = useList ? &bound->Polygons[bound->ListPolygons[i]] : &bound->Polygons[i];
			polygonNormal.Set(polygon->Normal);
			offset.Subtract(center, bound->Vertices[polygon->GetVertexIndex(0)]);
			float dot = polygonNormal.Dot(direction);
			if (dot < 0.0f) {
				float speed = dot * length;
				t = -(polygonNormal.Dot(offset) / (dot * length));
				if (t > 0.0f && speed < 0.0f) {
					if (1.0f - radius / speed >= t) {
						hitDepth = (1.0f - t - radius / speed) * length;
						if (hitDepth < length && hitDepth > depth) {
							offset.AddScaled(center, direction, length - hitDepth);
							end.SubtractScaled(offset, polygonNormal, radius * 1.01f);
							segment.Set(offset, end, 1);
							if (polygon->DetectSegmentDirected(boundVertices, segment.StartPos, segment.EndPos)) {
								depth = hitDepth;
								position.SubtractScaled(offset, polygonNormal, radius);
								normal.Set(polygonNormal);
								isHit = true;
							}
						}
					}
				}
			}
		}
	}
	int numEdges = useList ? bound->NumListEdges : bound->NumEdges;
	if (!isSweep) {
		for (int i = 0; i < numEdges; i++) {
			const phPolyPair *edge = useList ? &bound->Edges[bound->ListEdges[i]] : &bound->Edges[i];
			int type = FindImpactEdgeToShaft(center, end, bound->Vertices[edge->GetVertex1()], bound->Vertices[edge->GetVertex2()], radius, &index,
				&hitNormal, &hitDepth, &hitPosition, &t);
			if (type != 3 && type != 4 && hitDepth > depth) {
				depth = hitDepth;
				position.SubtractScaled(hitPosition, hitNormal, radius - hitDepth);
				normal.Set(hitNormal);
				isHit = true;
			}
		}
	} else {
		for (int i = 0; i < numEdges; i++) {
			int index = useList ? bound->ListEdges[i] : i;
			const phPolyPair *edge = &bound->Edges[index];
			direction.Set(bound->Vertices[edge->GetVertex1()]);
			edgeVector.Subtract(bound->Vertices[edge->GetVertex2()], direction);
			offset.Set(center);
			offset.Add(axis);
			Vector3 buffer;
			edgeNormal = bound->GetEdgeNormal(index, buffer);
			if (SweptSphereToEdge(center, axis, offset, direction, edgeVector, radius, length, edgeNormal, bound->GetEdgeCosine(index), hitDepth,
				hitPolygonPosition, hitNormal)) {
				depth = hitDepth;
				position.Set(hitPolygonPosition);
				normal.Set(hitNormal);
				isHit = true;
			}
		}
	}
	return isHit;
}
