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
