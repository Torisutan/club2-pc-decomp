// Not exact yet, from src/age/ph/polygon.cpp.

#include "ph/polygon.h"
#include "ph/intersection.h"
#include "vector/geometry.h"

// The exe copies eight dwords with single moves, this gives rep movsd.
// 0x005D18E0
void phPolygon::Copy(const phPolygon &polygon)
{
	*this = polygon;
}

// The cross product multiplies b.y by a.z the other way around.
// 0x005D1920
void phPolygon::CalculateNormal(const Vector3 *vertices)
{
	unsigned char material = Material;
	Vector3 a, b;
	a.Subtract(vertices[Vertices[2]], vertices[Vertices[1]]);
	b.Subtract(vertices[Vertices[0]], vertices[Vertices[1]]);
	Normal.Cross(a, b);
	Area = Normal.Mag2();
	if (Area > 1e-12f) {
		float mag = sqrtf(Area);
		Normal.Scale(1.0f / mag);
		Area = mag * 0.5f;
	}
	if (Vertices[3]) {
		const Vector3 &v3 = vertices[Vertices[3]];
		a.Subtract(vertices[Vertices[0]], v3);
		b.Subtract(vertices[Vertices[2]], v3);
		Vector3 other;
		other.Cross(a, b);
		Area += other.Mag() * 0.5f;
	}
	Material = material;
}

// The exe has the end of the function more than once.
// 0x005D1C30
int phPolygon::TestSegmentUndirected(const Vector3 *vertices, const phSegment &segment, phIntersection *intersection, float maxDistance,
	float minDistance) const
{
	const Vector3 &v0 = vertices[Vertices[0]];
	const Vector3 &v1 = vertices[Vertices[1]];
	const Vector3 &v2 = vertices[Vertices[2]];
	const Vector3 &v3 = vertices[Vertices[3]];
	Vector3 dir;
	dir = segment.EndPos - segment.StartPos;
	float startDist, endDist, t;
	int hit = FUN_0060e6e0(segment.StartPos, dir, segment.EndPos, Normal, v0, v1, v2, Vertices[3] ? &v3 : 0, &startDist, &endDist, &t) == 0;
	if (hit) {
		if (t < minDistance && t > maxDistance)
			return 0;
		intersection->Position = dir * t + segment.StartPos;
		intersection->Normal = Normal;
		intersection->Distance = t;
		if (startDist > 0.0f) {
			intersection->Depth = -endDist;
			intersection->IsFront = true;
		} else {
			intersection->Depth = -startDist;
			intersection->IsFront = false;
		}
	}
	return hit;
}
