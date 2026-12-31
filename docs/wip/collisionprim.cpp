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
