// Close, not exact. Belongs in src/age/vector/geometry.cpp.
#include "vector/geometry.h"
#include "vector/matrix34.h"

// Only the operand order of the last dot product differs (8 instructions). It is exact with
// -(d.y * normal.y + d.x * normal.x + normal.z * d.z), which nobody would write.
// 0x0060E320
float DistanceLineToPoint(const Vector3 &start, const Vector3 &dir, const Vector3 &point)
{
	Vector3 d;
	d.Subtract(start, point);
	Vector3 normal;
	normal.Cross(d, dir);
	normal.Cross(dir);
	normal.Normalize();
	return -normal.Dot(d);
}

// The operand order in the cross tests and one pointer load differ (14 instructions).
// Segment to box around the origin.
// 0x0060F620
bool FUN_0060f620(const Vector3 &start, const Vector3 &end, const Vector3 &halfSize)
{
	Vector3 mid;
	mid.Average(start, end);
	Vector3 negStart;
	negStart.Negate(start);
	Vector3 dir;
	dir.Average(negStart, end);
	Vector3 cross;
	cross.Cross(dir, mid);

	Vector3 absMid, absDir, absCross;
	absMid.Abs(mid);
	absDir.Abs(dir);
	absCross.Abs(cross);

	Vector3 half;
	half.Set(halfSize);
	half.x += 1e-6f;
	half.y += 1e-6f;
	half.z += 1e-6f;

	if (absMid.x > absDir.x + half.x
		|| absMid.y > absDir.y + half.y
		|| absMid.z > absDir.z + half.z
		|| absCross.x > half.y * absDir.z + half.z * absDir.y
		|| absCross.y > half.x * absDir.z + half.z * absDir.x
		|| absCross.z > half.x * absDir.y + half.y * absDir.x)
		return false;
	return true;
}

// The functions below were tried inside src/age/vector/geometry.cpp, after FUN_00610040. They have to be compiled there: the
// compiler uses which registers the functions already compiled in the same file change.

// Segment to segment. Two parts differ (15 to 30 instructions): the operand order of three dot products and an extra copy of e.y
// kept in the division, and retail stores t to memory and loads it again before *t2 = t.
// Tried: all term orders of d.Dot(bDir), d.Dot(e) and e.Mag2() (15 lines left with zyx, xyz, yxz), t and e.Mag2() in shared or separate
// variables, *t2 = t chained. d is reused as the point on the first segment, which fixed the stack.
// 0x00610870
bool FUN_00610870(const Vector3 &a, const Vector3 &aDir, const Vector3 &b, const Vector3 &bDir, float *t1, float *t2)
{
	float mag2 = bDir.Mag2();
	if (mag2 > 1e-6f) {
		float inv = 1.0f / mag2;
		Vector3 d, e;
		d.Set(a);
		d.Subtract(b);
		d.SubtractScaled(bDir, d.Dot(bDir) * inv);
		e.Set(aDir);
		e.SubtractScaled(bDir, aDir.Dot(bDir) * inv);
		float eMag2 = e.Mag2();
		if (eMag2 > 1e-6f)
			*t1 = -(d.Dot(e) / eMag2);
		else
			*t1 = 0.5f;

		d.AddScaled(a, aDir, *t1);
		float t = FindTValueSegToPoint(b, bDir, d);
		*t2 = t;
		return *t1 > 0.0f && *t1 < 1.0f && t > 0.0f && t < 1.0f;
	}
	*t2 = 0.5f;
	float t = FindTValueSegToPoint(a, aDir, b);
	*t1 = t;
	return t > 0.0f && t < 1.0f;
}

// Segment to an axis-aligned box. Only one fstp (s.z) is placed two instructions too early. Probably right once
// SegmentToBoxIntersections (0x0060EBE0) is written in the same file, not checked.
int SegmentToBoxIntersections(const Vector3 &start, const Vector3 &dir, const Vector3 &halfSize,
	float *t1, float *t2, Vector3 *normal1, Vector3 *normal2, int *side1, int *side2);

// 0x006112B0
int FUN_006112b0(const Vector3 &start, const Vector3 &dir, const Vector3 &boxMin, const Vector3 &boxMax,
	float *t1, float *t2, Vector3 *normal1, Vector3 *normal2, int *side1, int *side2)
{
	Vector3 center, halfSize, s;
	center.Average(boxMin, boxMax);
	halfSize.Subtract(boxMax, center);
	s.Subtract(start, center);
	return SegmentToBoxIntersections(s, dir, halfSize, t1, t2, normal1, normal2, side1, side2);
}

// First draft, compiled once. Two flat boxes, given by centre, direction, width and length. GetCorners is not inlined here, but
// its code is in the function twice in retail, so it has to be written out. The last loop tests half1 again, as retail does.
// The corners of a flat box with its centre at x, z, turned by an angle. y is 0.
inline void GetCorners(float x, float z, float c, float s, const Vector3 &halfSize, Vector3 *corners)
{
	float xc = halfSize.x * c;
	float zc = halfSize.z * c;
	float xs = halfSize.x * s;
	float zs = halfSize.z * s;
	corners[0].Set(x + xc - zs, 0.0f, z + xs + zc);
	corners[1].Set(x + xc + zs, 0.0f, z + xs - zc);
	corners[2].Set(x - xc + zs, 0.0f, z - xs - zc);
	corners[3].Set(x - xc - zs, 0.0f, z - xs + zc);
}

// 0x00610240
bool FUN_00610240(const Vector3 &pos1, const Vector3 &dir1, float width1, float length1,
	const Vector3 &pos2, const Vector3 &dir2, float width2, float length2)
{
	Vector3 d, half1, half2;
	Vector3 corners[4];
	d.Set(pos2.x - pos1.x, 0.0f, pos2.z - pos1.z);
	float x = d.x * dir1.x + d.z * dir1.z;
	float z = d.z * dir1.x - d.x * dir1.z;
	float c = dir1.x * dir2.x + dir1.z * dir2.z;
	float s = dir1.x * dir2.z - dir2.x * dir1.z;
	half1.Set(width1 * 0.5f, 0.0f, length1 * 0.5f);
	half2.Set(width2 * 0.5f, 0.0f, length2 * 0.5f);
	GetCorners(x, z, c, s, half2, corners);
	int i;
	for (i = 0; i < 4; i++) {
		if (corners[i].x <= half1.x && -half1.x <= corners[i].x && corners[i].z <= half1.z && -half1.z <= corners[i].z)
			return true;
	}

	d.Negate();
	x = d.x * dir2.x + d.z * dir2.z;
	z = d.z * dir2.x - d.x * dir2.z;
	s = dir2.x * dir1.z - dir1.x * dir2.z;
	GetCorners(x, z, c, s, half1, corners);
	for (i = 0; i < 4; i++) {
		if (corners[i].x <= half2.x && -half2.x <= corners[i].x && corners[i].z <= half2.z && -half2.z <= corners[i].z)
			return true;
	}

	int j = 3;
	for (i = 0; i < 4; i++) {
		if (FUN_0060fd60(corners[j], corners[i], half1))
			return true;
		j = i;
	}
	return false;
}

// First draft, compiled once, far off from the start: retail keeps a second copy of normal. An edge (a, aDir) moving by move
// against the edge (b, bDir). SameSign has the same meaning as retail but another shape: retail does not cl; xor cl, dl; test cl, 1 on
// the two sign bits. FUN_0060e6e0 uses it too. "t < 0.0f && t > 1.0f" is what retail tests.
inline bool SameSign(float a, float b)
{
	return ((*(unsigned int *)&a >> 31) ^ (*(unsigned int *)&b >> 31)) == 0;
}

// 0x00610AA0
bool FUN_00610aa0(const Vector3 &a, const Vector3 &aMoved, const Vector3 &aDir, const Vector3 &b, const Vector3 &bEnd,
	const Vector3 &bDir, const Vector3 &move, Vector3 *aPoint, Vector3 *bPoint, float *dist)
{
	Vector3 normal, d;
	normal.Cross(aDir, move);
	float mag2 = normal.Mag2();
	if (mag2 <= 1e-6f)
		return false;

	d.Set(bEnd);
	d.Subtract(a);
	float d1 = d.Dot(normal);
	d.Subtract(b, a);
	float d0 = d.Dot(normal);
	if (SameSign(d0, d1))
		return false;

	float inv = 1.0f / sqrtf(mag2);
	d0 *= inv;
	d1 *= inv;
	float t = d0 / (d0 - d1);
	if (t < 0.0f && t > 1.0f)
		return false;

	Vector3 p, e, side;
	p.Set(b);
	p.AddScaled(bDir, t);
	normal.Scale(inv);
	e.Subtract(p, a);
	side.Cross(aDir, normal);
	if (side.Dot(e) > 0.0f)
		return false;
	side.Negate();
	e.Subtract(move);
	e.Subtract(aDir);
	if (side.Dot(e) > 0.0f)
		return false;
	side.Cross(move, normal);
	e.Add(move);
	if (side.Dot(e) > 0.0f)
		return false;
	side.Negate();
	e.Subtract(move);
	e.Add(aDir);
	if (side.Dot(e) > 0.0f)
		return false;

	bPoint->AddScaled(b, bDir, t);
	normal.Cross(move, bDir);
	d.Subtract(aMoved, b);
	d1 = d.Dot(normal);
	d.Subtract(a, b);
	inv = 1.0f / sqrtf(normal.Mag2());
	d0 = d.Dot(normal) * inv;
	float den = d0 - d1 * inv;
	if (fabsf(den) > 1e-6f) {
		float u = d0 / den;
		if (u >= 0.0f && u <= 1.0f) {
			aPoint->AddScaled(a, aDir, u);
			*dist = DistanceLineToLine(a, aDir, b, bDir, &d, 1e-6f);
			return true;
		}
	}
	return false;
}
