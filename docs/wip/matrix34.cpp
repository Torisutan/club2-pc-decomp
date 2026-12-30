// Formulas follow OpenMM2 (GPL-3.0), code/midtown2/vector7/matrix34.cpp.
// Not exact yet, kept out of src/. Differences: see docs/handoff.md, "Known gaps".
#include "vector/matrix34.h"
#include "vector/quaternion.h"

// 0x00607750
void Matrix34::FromEulersYXZ(const Vector3 &e)
{
	float cx, sy, cz, cy, sz, sx;

	if (e.x == 0.0f) {
		sx = 0.0f;
		cx = 1.0f;
	} else {
		SinCos(e.x, sx, cx);
	}
	if (e.y == 0.0f) {
		sy = 0.0f;
		cy = 1.0f;
	} else {
		SinCos(e.y, sy, cy);
	}
	if (e.z == 0.0f) {
		sz = 0.0f;
		cz = 1.0f;
	} else {
		SinCos(e.z, sz, cz);
	}

	a.x = cy * cz - sz * sx * sy;
	a.y = cy * sz + sx * sy * cz;
	a.z = -(sy * cx);
	b.x = -(cx * sz);
	b.y = cz * cx;
	c.x = sz * sx * cy + sy * cz;
	b.z = sx;
	c.y = sy * sz - sx * cz * cy;
	c.z = cy * cx;
}

// 0x00607BD0
void Matrix34::FromQuaternion(const Quaternion &q)
{
	float x = 1.4142135f * q.x;
	float y = 1.4142135f * q.y;
	float z = 1.4142135f * q.z;
	float w = q.w * 1.4142135f;

	float zw = w * z;
	float xy = y * x;
	a.y = zw + xy;
	b.x = xy - zw;
	float xz = z * x;
	float yw = w * y;
	a.z = xz - yw;
	c.x = yw + xz;
	float yz = y * z;
	float xw = x * w;
	b.z = yz + xw;
	c.y = yz - xw;
	float yy = y * y;
	float zz = z * z;
	float xx = x * x;
	b.y = 1.0f - (zz + xx);
	a.x = 1.0f - (zz + yy);
	c.z = 1.0f - (xx + yy);
}

// 0x00607E00
bool Matrix34::Inverse(const Matrix34 &m)
{
	float x = m.b.y * m.c.z - m.c.y * m.b.z;
	float y = m.b.x * m.c.z - m.c.x * m.b.z;
	float z = m.b.x * m.c.y - m.c.x * m.b.y;
	float largest = Max(
		Max(fabsf(m.a.x), fabsf(m.a.y), fabsf(m.a.z)),
		Max(fabsf(m.b.x), fabsf(m.b.y), fabsf(m.b.z)),
		Max(fabsf(m.c.x), fabsf(m.c.y), fabsf(m.c.z)));
	float det = m.a.x * x - m.a.y * y + m.a.z * z;
	if (fabsf(det) > largest * 3.6e-7f) {
		float inv = 1.0f / det;
		a.x = x * inv;
		b.x = -(y * inv);
		c.x = z * inv;
		d.x = -(m.d.x * a.x + m.d.y * b.x + m.d.z * c.x);

		x = m.a.y * m.c.z - m.c.y * m.a.z;
		y = m.a.x * m.c.z - m.c.x * m.a.z;
		z = m.a.x * m.c.y - m.c.x * m.a.y;
		a.y = -(x * inv);
		b.y = y * inv;
		c.y = -(z * inv);
		d.y = -(m.d.x * a.y + m.d.y * b.y + m.d.z * c.y);

		x = m.a.y * m.b.z - m.a.z * m.b.y;
		y = m.a.x * m.b.z - m.b.x * m.a.z;
		z = m.a.x * m.b.y - m.b.x * m.a.y;
		a.z = x * inv;
		b.z = -(y * inv);
		c.z = z * inv;
		d.z = -(m.d.x * a.z + m.d.y * b.z + m.d.z * c.z);
		return true;
	}
	return false;
}
