// File name and known function names from the Midtown Madness 2 linker map.
#include "geometry.h"
#include "mathutil.h"
#include "matrix34.h"
#include <float.h>

// 0x0060E110
bool IsPointBehindPlane(const Vector3 &point, const Vector3 &planePoint, const Vector3 &normal, float tolerance)
{
	Vector3 d;
	d.Set(point);
	d.Subtract(planePoint);
	if (d.Dot(normal) > -tolerance)
		return true;
	return false;
}

// Returns 1 if the closest point is the start, 2 if it is the end, 0 if it is in between.
// 0x0060E170
int FindClosestPointSegToOrigin(const Vector3 &start, const Vector3 &dir, Vector3 *closest, float *t)
{
	float num = -start.Dot(dir);
	*t = num;
	if (num <= 0.0f) {
		closest->Set(start);
		return 1;
	}

	float rest = dir.Mag2() - num;
	if (rest <= 0.0f) {
		closest->Add(start, dir);
		return 2;
	}

	closest->Scale(dir, num / (rest + num));
	closest->Add(start);
	return 0;
}

// 0x0060E250
float DistanceParallelLineToLine(const Vector3 &a, const Vector3 &b, const Vector3 &dir, Vector3 *normal)
{
	Vector3 d;
	d.Subtract(b, a);
	normal->Cross(d, dir);
	normal->Cross(dir);
	normal->Normalize();
	return -d.Dot(*normal);
}

// 0x0060E3F0
float FindTValueSegToOrigin(const Vector3 &start, const Vector3 &dir)
{
	float num = -start.Dot(dir);
	if (num <= 0.0f)
		return 0.0f;

	float mag2 = dir.Mag2();
	if (mag2 <= num)
		return 1.0f;
	return num / mag2;
}

// FindTValueSegToOrigin for an endless line.
// 0x0060E460
float FUN_0060e460(const Vector3 &start, const Vector3 &dir)
{
	float mag2 = dir.Mag2();
	if (mag2 == 0.0f)
		return 0.0f;
	return start.Dot(dir) * (-1.0f / mag2);
}

// Segment to triangle. Returns 0 if they meet.
// 0x0060E4C0
int FUN_0060e4c0(const Vector3 &start, const Vector3 &dir, const Vector3 &end, const Vector3 &normal,
	const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, float *startDist, float *endDist, float *t)
{
	Vector3 d, e, e1, e2, p;
	d.Subtract(start, v0);
	*startDist = (d.x * normal.x + d.y * normal.y + d.z * normal.z);
	if (*startDist < 0.0f)
		return 2;

	e.Subtract(end, v0);
	*endDist = e.Dot(normal);
	if (*endDist >= 0.0f)
		return 2;

	*t = *startDist / (*startDist - *endDist);
	if (*t < 0.0f || *t > 1.0f)
		return 3;

	e1.Subtract(v1, v0);
	e2.Subtract(v2, v0);

	p.Cross(dir, e2);
	float det = (e1.x * p.x + e1.y * p.y + e1.z * p.z);
	if (det < 7.62939453125e-06f)
		return 1;

	float u = d.Dot(p);
	if (u < 0.0f || u > det)
		return 4;

	e.Cross(d, e1);
	float v = dir.Dot(e);
	if (v < 0.0f || u + v > det)
		return 5;
	return 0;
}

// 0x0060EA70
int SegmentToSphereIntersections(const Vector3 &start, const Vector3 &dir, float radius2, float *t1, float *t2)
{
	float dot = start.Dot(dir);
	float startMag2 = start.Mag2();
	float inv = 1.0f / dir.Mag2();
	float mid = dot * inv;
	float disc = (dot * mid - (startMag2 - radius2)) * inv;
	if (disc < 0.0f)
		return 0;

	Vector3 end;
	end.Add(start, dir);
	bool startInside = startMag2 <= radius2;
	bool endInside = (end.y * end.y + end.z * end.z + end.x * end.x) <= radius2;
	if (startInside) {
		if (!endInside) {
			*t1 = sqrtf(disc) - mid;
			return 1;
		}
	} else {
		float root = sqrtf(disc);
		*t1 = -mid - root;
		if (*t1 < 0.0f || *t1 > 1.0f)
			return 0;
		*t2 = root - mid;
		if (*t2 <= 1.0f)
			return 2;
		return 1;
	}
	return 0;
}

// Sphere to oriented box.
// 0x0060F100
int FUN_0060f100(const Vector3 &center, float radius, const Vector3 &boxMin, const Vector3 &boxMax,
	const Matrix34 &box, float *dist2)
{
	Vector3 p;
	p.DotTranspose(center, box);

	float radius2 = radius * radius;
	float sum = 0.0f;
	float d;
	if (p.x < boxMin.x) {
		d = p.x - boxMin.x;
		sum += d * d;
	} else if (p.x > boxMax.x) {
		d = p.x - boxMax.x;
		sum += d * d;
	}
	if (p.y < boxMin.y) {
		d = p.y - boxMin.y;
		sum += d * d;
	} else if (p.y > boxMax.y) {
		d = p.y - boxMax.y;
		sum += d * d;
	}
	if (p.z < boxMin.z) {
		d = p.z - boxMin.z;
		sum += d * d;
	} else if (p.z > boxMax.z) {
		d = p.z - boxMax.z;
		sum += d * d;
	}

	if (dist2)
		*dist2 = sum;
	if (sum <= radius2)
		return 1;
	return 0;
}

// Keeps the smallest and the largest t. Returns the new count.
// 0x0060F230
int AddIntersection(float t, float *t1, float *t2, int side, int *side1, int *side2, int count)
{
	if (count == 0) {
		*t1 = t;
		*side1 = side;
		*t2 = t;
		*side2 = side;
		return 1;
	}
	if (t < *t1) {
		*t1 = t;
		*side1 = side;
	} else if (t > *t2) {
		*t2 = t;
		*side2 = side;
	}
	return 2;
}

// 0x0060F2B0
void FUN_0060f2b0(const Matrix34 &m, const Matrix34 &from, const Matrix34 &to, const Vector3 &offset, Vector3 &out)
{
	out.Subtract(from.d, to.d);
	Vector3 local;
	local.Dot3x3Transpose(out, from);
	out.Dot3x3(local, m);
	out.Add(offset);
}

// Triangle, or quad if v3 is given, to oriented box: false if a face of either separates them.
// 0x0060F380
bool FUN_0060f380(const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, const Vector3 *v3, const Vector3 &normal,
	const Vector3 &center, const Matrix34 &box, const Vector3 &halfSize)
{
	Vector3 d, e1, e2, e3;
	float t3 = 0.0f;
	e3.Zero();
	d.Subtract(v0, center);
	e1.Subtract(v1, v0);
	e2.Subtract(v2, v0);
	if (v3)
		e3.Subtract(*v3, v0);

	float dist = d.Dot(normal);
	float radius = fabsf(normal.Dot(box.a)) * halfSize.x
		+ fabsf(normal.Dot(box.c)) * halfSize.z + fabsf(normal.Dot(box.b)) * halfSize.y;
	if (dist > radius || dist < -radius)
		return false;

	const Vector3 *axis = &box.a;
	const float *half = &halfSize.x;
	for (int i = 0; i < 3; i++) {
		float t0 = axis[i].x * d.x + axis[i].y * d.y + axis[i].z * d.z;
		float low, high;
		low = high = t0;
		float t1 = axis[i].x * e1.x + axis[i].y * e1.y + axis[i].z * e1.z + t0;
		float t2 = axis[i].x * e2.x + axis[i].y * e2.y + axis[i].z * e2.z + t0;
		low = Min(low, t1);
		high = Max(high, t1);
		if (v3)
			t3 = axis[i].x * e3.x + axis[i].y * e3.y + axis[i].z * e3.z + t0;
		low = Min(low, t2);
		high = Max(high, t2);
		float h = half[i];
		float negH = -h;
		if (v3) {
			low = Min(low, t3);
			high = Max(high, t3);
		}
		if (low > h || high < negH)
			return false;
	}
	return true;
}

// The index of the largest value.
// 0x0060FAB0
int FUN_0060fab0(float a, float b)
{
	return a >= b ? 0 : 1;
}

// 0x0060FAD0
int FUN_0060fad0(float a, float b, float c)
{
	if (FUN_0060fab0(a, b) == 0)
		return FUN_0060fab0(a, c) == 0 ? 0 : 2;
	else
		return FUN_0060fab0(b, c) == 0 ? 1 : 2;
}

// 0x0060FB20
int FUN_0060fb20(float a, float b, float c, float d)
{
	int i = FUN_0060fad0(a, b, c);
	if (i == 0)
		return FUN_0060fab0(a, d) == 0 ? 0 : 3;
	else if (i == 1)
		return FUN_0060fab0(b, d) == 0 ? 1 : 3;
	else
		return FUN_0060fab0(c, d) == 0 ? 2 : 3;
}

// The index of the smallest value.
// 0x0060FBA0
int FUN_0060fba0(float a, float b)
{
	return a <= b ? 0 : 1;
}

// 0x0060FBC0
int FUN_0060fbc0(float a, float b, float c)
{
	if (FUN_0060fba0(a, b) == 0)
		return FUN_0060fba0(a, c) == 0 ? 0 : 2;
	else
		return FUN_0060fba0(b, c) == 0 ? 1 : 2;
}

// 0x0060FC10
int FUN_0060fc10(float a, float b, float c, float d)
{
	int i = FUN_0060fbc0(a, b, c);
	if (i == 0)
		return FUN_0060fba0(a, d) == 0 ? 0 : 3;
	else if (i == 1)
		return FUN_0060fba0(b, d) == 0 ? 1 : 3;
	else
		return FUN_0060fba0(c, d) == 0 ? 2 : 3;
}

// Is a point, relative to a, in the triangle a, b, c? Ignores y.
// 0x0060FC90
bool FUN_0060fc90(const Vector3 &point, const Vector3 &a, const Vector3 &b, const Vector3 &c)
{
	float bx = b.x - a.x;
	float bz = b.z - a.z;
	Vector3 ac;
	ac.x = c.x - a.x;
	ac.z = c.z - a.z;
	float det = ac.x * bz - ac.z * bx;
	if (det == 0.0f)
		return false;

	float inv = 1.0f / det;
	float u = (ac.x * point.z - ac.z * point.x) * inv;
	float v = (point.x * bz - point.z * bx) * inv;
	if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f)
		return true;
	return false;
}

// Segment to box around the origin. Ignores y.
// 0x0060FD60
bool FUN_0060fd60(const Vector3 &start, const Vector3 &end, const Vector3 &halfSize)
{
	int side = -1;
	float tMin = -1.0f;
	float tMax = 2.0f;
	Vector3 dir;
	dir.x = end.x - start.x;
	dir.z = end.z - start.z;
	float inv, t;

	if (dir.x == 0.0f) {
		if (fabsf(start.x) > halfSize.x)
			return false;
	} else {
		inv = 1.0f / dir.x;
		if (start.x < end.x) {
			t = (halfSize.x - start.x) * inv;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f)
				tMax = t;
			t = (-halfSize.x - start.x) * inv;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f) {
				tMin = t;
				side = 1;
			}
		} else {
			t = (halfSize.x - start.x) * inv;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f) {
				tMin = t;
				side = 2;
			}
			t = (-halfSize.x - start.x) * inv;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f)
				tMax = t;
		}
		if (tMin > tMax)
			return false;
	}

	if (dir.z == 0.0f) {
		if (fabsf(start.z) > halfSize.z)
			return false;
	} else {
		inv = 1.0f / dir.z;
		if (start.z < end.z) {
			t = (halfSize.z - start.z) * inv;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f && t < tMax)
				tMax = t;
			t = (-halfSize.z - start.z) * inv;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f && t > tMin) {
				side = 5;
				tMin = t;
			}
		} else {
			t = (halfSize.z - start.z) * inv;
			if (t > 1.0f)
				return false;
			if (t >= 0.0f && t > tMin) {
				side = 6;
				tMin = t;
			}
			t = (-halfSize.z - start.z) * inv;
			if (t < 0.0f)
				return false;
			if (t <= 1.0f && t < tMax)
				tMax = t;
		}
	}
	if (tMin > tMax)
		return false;
	if (side >= 0)
		return true;
	return false;
}

// Segment a, b to segment c, d in 2D.
// 0x00610040
bool FUN_00610040(float ax, float ay, float bx, float by, float *t,
	float cx, float cy, float dx, float dy, float *s, bool oneSided)
{
	float abx = bx - ax;
	float aby = by - ay;
	float cdx = dx - cx;
	float cdy = dy - cy;
	float det = cdy * abx - cdx * aby;
	if ((oneSided && det < 1e-5f) || fabs(det) < 1e-5f) {
		*t = FLT_MAX;
		*s = FLT_MAX;
		return false;
	}

	if (fabs(cdx) < 1e-5f) {
		*t = (cx - ax) / abx;
		if (*t >= 0.0f && *t <= 1.0f) {
			*s = (*t * aby + ay - cy) / cdy;
			if (*s >= 0.0f && *s <= 1.0f)
				return true;
		}
	} else if (fabs(cdy) < 1e-5f) {
		*t = (cy - ay) / aby;
		if (*t >= 0.0f && *t <= 1.0f) {
			*s = (*t * abx + ax - cx) / cdx;
			if (*s >= 0.0f && *s <= 1.0f)
				return true;
		}
	} else {
		*t = ((cx - ax) * cdy + (ay - cy) * cdx) / det;
		if (*t >= 0.0f && *t <= 1.0f) {
			*s = (*t * abx + ax - cx) / cdx;
			if (*s >= 0.0f && *s <= 1.0f)
				return true;
		}
	}
	return false;
}
