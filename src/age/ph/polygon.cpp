#include "ph/polygon.h"
#include "ph/intersection.h"
#include "vector/geometry.h"
#include <string.h>

bool phPolygon::IsLoading;

// 0x005D18A0
phPolygon::phPolygon()
{
	if (!IsLoading) {
		for (int i = 0; i < 4; i++) {
			Vertices[i] = 0;
			Edges[i] = 0;
		}
		Normal.Set(0.0f, 0.0f, 1.0f);
	}
}

// 0x005D18E0
void phPolygon::Copy(const phPolygon &polygon)
{
	Normal.Set(polygon.Normal);
	Area = polygon.Area;
	memcpy(Vertices, polygon.Vertices, sizeof(Vertices));
	memcpy(Edges, polygon.Edges, sizeof(Edges));
}

// 0x005D1920
void phPolygon::CalculateNormal(const Vector3 *vertices)
{
	unsigned char material = Material;
	Vector3 a, b;
	a.Subtract(vertices[Vertices[2]], vertices[Vertices[1]]);
	b.Subtract(vertices[Vertices[0]], vertices[Vertices[1]]);
	Normal.Cross(a, b);
	Area = Normal.Length2();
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
		Area += other.Length() * 0.5f;
	}
	Material = material;
}

// 0x005D1AB0
int phPolygon::TestSegmentDirected(const Vector3 *vertices, const phSegment &segment, phIntersection *intersection, float maxDistance) const
{
	const Vector3 &v0 = vertices[Vertices[0]];
	const Vector3 &v1 = vertices[Vertices[1]];
	const Vector3 &v2 = vertices[Vertices[2]];
	Vector3 dir;
	dir.Subtract(segment.EndPos, segment.StartPos);
	float startDist, endDist, t;
	int result = FUN_0060e4c0(segment.StartPos, dir, segment.EndPos, Normal, v0, v1, v2, &startDist, &endDist, &t);
	if (result >= 4 && Vertices[3]) {
		const Vector3 &v3 = vertices[Vertices[3]];
		result = FUN_0060e4c0(segment.StartPos, dir, segment.EndPos, Normal, v0, v2, v3, &startDist, &endDist, &t);
	}
	int hit = result == 0;
	if (hit) {
		if (t > maxDistance)
			return 0;
		intersection->Position = dir * t + segment.StartPos;
		intersection->Normal = Normal;
		intersection->Distance = t;
		intersection->Depth = -endDist;
		intersection->IsFront = true;
	}
	return hit;
}

// 0x005D2540
void phPolygon::InitTriangle(unsigned short v0, unsigned short v1, unsigned short v2, const Vector3 *vertices)
{
	Vertices[0] = v0;
	Vertices[1] = v1;
	Vertices[2] = v2;
	Vertices[3] = 0;
	CalculateNormal(vertices);
}

// 0x005D2570
void phPolygon::InitQuad(unsigned short v0, unsigned short v1, unsigned short v2, unsigned short v3, const Vector3 *vertices)
{
	Vertices[0] = v0;
	Vertices[1] = v1;
	Vertices[2] = v2;
	Vertices[3] = v3;
	CalculateNormal(vertices);
}
