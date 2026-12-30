// Not exact yet, kept out of src/. Differences: see docs/handoff.md, "Known gaps".
#include "vector/matrix44.h"
#include "vector/vector3.h"

// 0x0060A4A0
void Matrix44::Inverse()
{
	float det = Determinant();
	float inv = 1.0f / det;

	Matrix44 m;
	m.a.x = Det3x3(b.y, b.z, b.w, c.y, c.z, c.w, d.y, d.z, d.w) * inv;
	m.b.x = -(Det3x3(b.x, b.z, b.w, c.x, c.z, c.w, d.x, d.z, d.w) * inv);
	m.c.x = Det3x3(b.x, b.y, b.w, c.x, c.y, c.w, d.x, d.y, d.w) * inv;
	m.d.x = -(Det3x3(b.x, b.y, b.z, c.x, c.y, c.z, d.x, d.y, d.z) * inv);
	m.a.y = -(Det3x3(a.y, a.z, a.w, c.y, c.z, c.w, d.y, d.z, d.w) * inv);
	m.b.y = Det3x3(a.x, a.z, a.w, c.x, c.z, c.w, d.x, d.z, d.w) * inv;
	m.c.y = -(Det3x3(a.x, a.y, a.w, c.x, c.y, c.w, d.x, d.y, d.w) * inv);
	m.d.y = Det3x3(a.x, a.y, a.z, c.x, c.y, c.z, d.x, d.y, d.z) * inv;
	m.a.z = Det3x3(a.y, a.z, a.w, b.y, b.z, b.w, d.y, d.z, d.w) * inv;
	m.b.z = -(Det3x3(a.x, a.z, a.w, b.x, b.z, b.w, d.x, d.z, d.w) * inv);
	m.c.z = Det3x3(a.x, a.y, a.w, b.x, b.y, b.w, d.x, d.y, d.w) * inv;
	m.d.z = -(Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, d.x, d.y, d.z) * inv);
	m.a.w = -(Det3x3(a.y, a.z, a.w, b.y, b.z, b.w, c.y, c.z, c.w) * inv);
	m.b.w = Det3x3(a.x, a.z, a.w, b.x, b.z, b.w, c.x, c.z, c.w) * inv;
	m.c.w = -(Det3x3(a.x, a.y, a.w, b.x, b.y, b.w, c.x, c.y, c.w) * inv);
	m.d.w = Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z) * inv;
	Set(m);
}
