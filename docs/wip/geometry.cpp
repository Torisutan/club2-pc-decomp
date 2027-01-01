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

// Segment to an axis-aligned box. Only one fstp (s.z) is placed ten instructions too early, also now that SegmentToBoxIntersections is in
// the same file. Tried: s.Set and Subtract, a local for the result, s before halfSize, another order of the declarations.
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

// Segment to a box around the origin. Right size, only the registers of side and dir are swapped (esi and edi) and hasMax = false is
// stored from bl. Tried: all orders of the first five locals, both bools set in one statement, three forms of the end. Place: after
// FUN_0060f380. 10 variants.
// 0x0060F800
bool FUN_0060f800(const Vector3 &start, const Vector3 &dir, const Vector3 &halfSize, float *t1, float *t2)
{
	int side = -1;
	float tMin = -1.0f;
	float tMax = 2.0f;
	bool hasMin = false;
	bool hasMax = false;
	float inv, t;

	if (dir.x == 0.0f) {
		if (fabsf(start.x) > halfSize.x)
			return false;
	} else {
		hasMin = true;
		hasMax = true;
		inv = 1.0f / dir.x;
		if (dir.x > 0.0f) {
			tMax = (halfSize.x - start.x) * inv;
			side = 1;
			tMin = (-halfSize.x - start.x) * inv;
		} else {
			tMin = (halfSize.x - start.x) * inv;
			side = 2;
			tMax = (-halfSize.x - start.x) * inv;
		}
		if (tMin > tMax)
			return false;
	}

	if (dir.y == 0.0f) {
		if (fabsf(start.y) > halfSize.y)
			return false;
	} else {
		inv = 1.0f / dir.y;
		if (dir.y > 0.0f) {
			t = (halfSize.y - start.y) * inv;
			if (!hasMax || t < tMax) {
				tMax = t;
				hasMax = true;
			}
			t = (-halfSize.y - start.y) * inv;
			if (!hasMin || t > tMin) {
				tMin = t;
				side = 3;
				hasMin = true;
			}
		} else {
			t = (halfSize.y - start.y) * inv;
			if (!hasMin || t > tMin) {
				tMin = t;
				side = 4;
				hasMin = true;
			}
			t = (-halfSize.y - start.y) * inv;
			if (!hasMax || t < tMax) {
				tMax = t;
				hasMax = true;
			}
		}
	}
	if (tMin > tMax)
		return false;

	if (dir.z == 0.0f) {
		if (fabsf(start.z) > halfSize.z)
			return false;
	} else {
		inv = 1.0f / dir.z;
		if (dir.z > 0.0f) {
			t = (halfSize.z - start.z) * inv;
			if (!hasMax || t < tMax)
				tMax = t;
			t = (-halfSize.z - start.z) * inv;
			if (!hasMin || t > tMin) {
				tMin = t;
				side = 5;
			}
		} else {
			t = (halfSize.z - start.z) * inv;
			if (!hasMin || t > tMin) {
				tMin = t;
				side = 6;
			}
			t = (-halfSize.z - start.z) * inv;
			if (!hasMax || t < tMax)
				tMax = t;
		}
	}
	if (tMin > tMax || side < 0)
		return false;

	if (t1)
		*t1 = tMin;
	if (t2)
		*t2 = tMax;
	return true;
}

// Right size; the order of the terms of the first distance (retail z, x, y) and the squared length in the last loop differ. Retail
// stores dx, dy, dz with fst and calculates on the stack. That is the code of an inlined middle.Dist2(*point), which shares the
// differences with the lines after it: with it and d.Subtract + AddScaled only copies of dist2 and r2 were left, but the frame was 16
// bytes too big. Not tried: Dist2 together with the three floats. Place: before IsPointBehindPlane. 10 variants.
// Ritter's bounding sphere: starts with the pair of extreme points that is farthest apart and grows it over the others.
// 0x0060D540
void ComputeBoundSphere(int count, const Vector3 *points, int stride, Vector3 *min, Vector3 *max, Vector3 *center, float *radius)
{
	if (count <= 0) {
		if (min)
			min->Set(0.0f, 0.0f, 0.0f);
		if (max)
			max->Set(0.0f, 0.0f, 0.0f);
		if (center)
			center->Set(0.0f, 0.0f, 0.0f);
		if (radius)
			*radius = 0.0f;
		return;
	}

	Vector3 minX, maxX, minY, maxY, minZ, maxZ;
	maxX.Set(0.0f, 0.0f, 0.0f);
	minX.Set(0.0f, 0.0f, 0.0f);
	maxY.Set(0.0f, 0.0f, 0.0f);
	minY.Set(0.0f, 0.0f, 0.0f);
	maxZ.Set(0.0f, 0.0f, 0.0f);
	minZ.Set(0.0f, 0.0f, 0.0f);
	minX.x = minY.y = minZ.z = 1e8f;
	maxX.x = maxY.y = maxZ.z = -1e8f;

	int i;
	const Vector3 *point = points;
	for (i = 0; i < count; i++) {
		if (point->x < minX.x || (point->x == minX.x && point->y <= minX.y && point->z <= minX.z))
			minX = *point;
		if (point->x > maxX.x || (point->x == maxX.x && point->y >= maxX.y && point->z >= maxX.z))
			maxX = *point;
		if (point->y < minY.y || (point->y == minY.y && point->x <= minY.x && point->z <= minY.z))
			minY = *point;
		if (point->y > maxY.y || (point->y == maxY.y && point->x >= maxY.x && point->z >= maxY.z))
			maxY = *point;
		if (point->z < minZ.z || (point->z == minZ.z && point->x <= minZ.x && point->y <= minZ.y))
			minZ = *point;
		if (point->z > maxZ.z || (point->z == maxZ.z && point->x >= maxZ.x && point->y >= maxZ.y))
			maxZ = *point;
		point = (const Vector3 *)((const char *)point + stride);
	}

	float distX = minX.Dist2(maxX);
	float distY = minY.Dist2(maxY);
	float distZ = minZ.Dist2(maxZ);
	Vector3 middle, d;
	if (distX > distY && distX > distZ) {
		middle = minX;
		middle.Add(maxX);
		middle.Scale(0.5f);
		d.Subtract(middle, maxX);
	} else if (distY > distX && distY > distZ) {
		middle = minY;
		middle.Add(maxY);
		middle.Scale(0.5f);
		d.Subtract(middle, maxY);
	} else {
		middle = minZ;
		middle.Add(maxZ);
		middle.Scale(0.5f);
		d.Subtract(middle, maxZ);
	}
	float r2 = d.Mag2();
	float r = sqrtf(r2);

	point = points;
	for (i = 0; i < count; i++) {
		float dx = middle.x - point->x;
		float dy = middle.y - point->y;
		float dz = middle.z - point->z;
		float dist2 = Mag2(dx, dy, dz);
		if (dist2 > r2) {
			float dist = sqrtf(dist2);
			r = (r + dist) * 0.5f;
			r2 = r * r;
			float scale = r / dist;
			middle.Set(point->x + dx * scale, point->y + dy * scale, point->z + dz * scale);
		}
		point = (const Vector3 *)((const char *)point + stride);
	}

	if (min)
		min->Set(minX.x, minY.y, minZ.z);
	if (max)
		max->Set(maxX.x, maxY.y, maxZ.z);
	if (center)
		center->Set(middle);
	if (radius)
		*radius = r;
}

// Right size and blocks. Retail keeps vertices only in eax at the start (ours hoists it into ebp, which shifts all registers), keeps
// cross.x on the x87 stack after cross.Dot(d) and pops it after the compare, and stores region[i] = 0 before it takes the address.
// Tried: indices or a vertex pointer, a reference to the next corner, % instead of Cross, cross in the loop, region[i] = 0 first. 10
// variants.
// A sphere against a convex polygon of up to four corners. The return values are in geometry.h.
// 0x0060DB90
int FUN_0060db90(const Vector3 &center, float radius, const Vector3 *vertices, int numVertices, const Vector3 &polygonNormal,
	Vector3 &position, Vector3 &polygonPosition, int *index, Vector3 &normal, float *depth)
{
	Vector3 d, next, edge, cross;
	int region[4];
	bool inside = true;
	int i, j;
	const Vector3 *vertex = vertices;

	d.Subtract(center, *vertex);
	float dist = d.Dot(polygonNormal);
	if (fabsf(dist) > radius)
		return 3;

	for (i = 0; i < numVertices; i++, vertex++) {
		j = (i + 1) % numVertices;
		d.Subtract(center, *vertex);
		region[i] = 0;
		edge.Subtract(vertices[j], *vertex);
		cross.Cross(polygonNormal, edge);
		if (cross.Dot(d) >= 0.0f) {
			region[i] = 1;
			continue;
		}
		inside = false;
		if (edge.Dot(d) < 0.0f) {
			region[i] = -1;
			continue;
		}
		next.Subtract(center, vertices[j]);
		if (next.Dot(edge) > 0.0f) {
			region[i] = -2;
			continue;
		}
		if (d.Dot(polygonNormal) <= 0.0f)
			continue;

		float startMag2 = d.Mag2();
		float endMag2 = next.Mag2();
		float edgeMag2 = edge.Mag2();
		float inv = 1.0f / edgeMag2;
		float diff = startMag2 - endMag2;
		float dist2 = ((startMag2 + endMag2) * 2.0f - edgeMag2 - diff * diff * inv) * 0.25f;
		float mag;
		if (dist2 > 0.0f) {
			if (dist2 > radius * radius)
				return 3;
			mag = sqrtf(dist2);
		} else {
			mag = 0.0f;
		}
		*index = i;
		*depth = radius - mag;
		float t2 = (startMag2 - dist2) * inv;
		if (t2 > 0.0f)
			polygonPosition.Scale(edge, sqrtf(t2));
		else
			polygonPosition.Zero();
		polygonPosition.Add(vertices[i]);
		normal.Subtract(center, polygonPosition);
		float mag2 = normal.Mag2();
		if (mag2 > 1e-6f)
			normal.Scale(1.0f / sqrtf(mag2));
		else
			normal = polygonNormal;
		position.SubtractScaled(polygonPosition, normal, *depth);
		return 1;
	}

	if (inside) {
		*index = 0;
		*depth = radius - dist;
		polygonPosition.SubtractScaled(center, polygonNormal, dist);
		position.SubtractScaled(center, polygonNormal, radius);
		normal = polygonNormal;
		return 2;
	}

	for (i = 0; i < numVertices; i++) {
		if (region[i] == -2) {
			j = (i + 1) % numVertices;
			if (region[j] == -1)
				break;
		}
	}
	polygonPosition = vertices[j];
	normal.Subtract(center, polygonPosition);
	float mag2 = normal.Mag2();
	if (radius * radius < mag2)
		return 3;
	*index = j;
	float mag;
	if (mag2 > 1e-6f) {
		mag = sqrtf(mag2);
		normal.Scale(1.0f / mag);
	} else {
		mag = 0.0f;
		normal = polygonNormal;
	}
	mag = radius - mag;
	*depth = mag;
	position.SubtractScaled(polygonPosition, normal, mag);
	return 0;
}

// Right size, structure and logic; the x87 order differs from the products on, and retail has one more stack slot. In retail the
// products halfSize.x * c ... are stored in memory while c and s stay on the x87 stack and are popped after them, as for the float
// parameters of an inline function. Tried: an inline for all four corners (too big, it is called), one for each corner (far off), d.Set
// and Subtract (right) against Subtract(a, b). 5 variants.
// If two boxes touch, seen from above: a corner of one inside the other, or an edge of the second through the first.
// 0x00610240
bool FUN_00610240(const Vector3 &pos1, const Vector3 &dir1, float width1, float length1,
	const Vector3 &pos2, const Vector3 &dir2, float width2, float length2)
{
	Vector3 d, half1, half2;
	Vector3 corners[4];
	float xc, zc, xs, zs;
	int i;

	d.Set(pos2);
	d.Subtract(pos1);
	float x = d.x * dir1.x + d.z * dir1.z;
	float z = d.z * dir1.x - d.x * dir1.z;
	float c = dir1.x * dir2.x + dir1.z * dir2.z;
	float s1 = dir1.x * dir2.z;
	float s2 = dir2.x * dir1.z;
	float s = s1 - s2;
	half1.Set(width1 * 0.5f, 0.0f, length1 * 0.5f);
	half2.Set(width2 * 0.5f, 0.0f, length2 * 0.5f);
	xc = half2.x * c;
	zc = half2.z * c;
	xs = half2.x * s;
	zs = half2.z * s;
	corners[0].Set(x + xc - zs, 0.0f, z + xs + zc);
	corners[1].Set(x + zs + xc, 0.0f, z + xs - zc);
	corners[2].Set(x - xc + zs, 0.0f, z - xs - zc);
	corners[3].Set(x - xc - zs, 0.0f, z - xs + zc);
	for (i = 0; i < 4; i++) {
		if (corners[i].x > half1.x || corners[i].x < -half1.x || corners[i].z > half1.z || corners[i].z < -half1.z)
			continue;
		return true;
	}

	d.Negate();
	x = d.x * dir2.x + d.z * dir2.z;
	z = d.z * dir2.x - d.x * dir2.z;
	s = s2 - s1;
	xc = half1.x * c;
	zc = half1.z * c;
	xs = half1.x * s;
	zs = half1.z * s;
	corners[0].Set(x + xc - zs, 0.0f, z + xs + zc);
	corners[1].Set(x + zs + xc, 0.0f, z + xs - zc);
	corners[2].Set(x - xc + zs, 0.0f, z - xs - zc);
	corners[3].Set(x - xc - zs, 0.0f, z - xs + zc);
	for (i = 0; i < 4; i++) {
		if (corners[i].x > half2.x || corners[i].x < -half2.x || corners[i].z > half2.z || corners[i].z < -half2.z)
			continue;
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

// Right size and structure, 85 lines differ: retail stores d0 once (fstp, then copies it as an integer before the sign test), side.x is
// the left factor in the last three dot products, and the loads of b in p.Set(b) stand in another order; the registers after that
// follow. Normal and side are set to aDir first and then crossed (Cross(v)), which is right. Tried: p = b, e.Dot(side), normal.Scale
// before p, p.AddScaled(b, bDir, t), early return instead of the outer if. 10 variants.
// An edge (a, aDir) moving by move against the edge from b to bEnd. The names are ours.
// 0x00610AA0
bool FUN_00610aa0(const Vector3 &a, const Vector3 &aMoved, const Vector3 &aDir, const Vector3 &b, const Vector3 &bEnd,
	const Vector3 &bDir, const Vector3 &move, Vector3 *aPoint, Vector3 *bPoint, float *dist)
{
	Vector3 normal, d, p, e, side;
	normal.Set(aDir);
	normal.Cross(move);
	float mag2 = normal.Mag2();
	if (mag2 > 1e-6f) {
		d.Set(bEnd);
		d.Subtract(a);
		float d1 = d.Dot(normal);
		d.Subtract(b, a);
		float d0 = d.Dot(normal);
		if (SameSign(d1, d0))
			return false;

		float inv = 1.0f / sqrtf(mag2);
		d0 *= inv;
		float t = d0 / (d0 - d1 * inv);
		if (t < 0.0f && t > 1.0f)
			return false;

		p.Set(b);
		p.AddScaled(bDir, t);
		normal.Scale(inv);
		e.Subtract(p, a);
		side.Set(aDir);
		side.Cross(normal);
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
	}
	return false;
}
