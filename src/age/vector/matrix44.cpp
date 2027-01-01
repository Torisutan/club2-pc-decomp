// Names from the Midtown Madness 2 linker map, which has the functions in the same order.
#include "matrix44.h"
#include "matrix34.h"

const Matrix44 M44_IDENTITY(	// 0x006796F0
	1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 1.0f);

inline void Swap(float &a, float &b)
{
	float t = b;
	b = a;
	a = t;
}

// 0x00609C20
void FUN_00609c20(Vector4 &out, const Vector4 &v, const Matrix44 &m)
{
	out.x = v.x * m.a.x + v.y * m.b.x + v.z * m.c.x + v.w * m.d.x;
	out.y = v.x * m.a.y + v.y * m.b.y + v.z * m.c.y + v.w * m.d.y;
	out.z = v.x * m.a.z + v.y * m.b.z + v.z * m.c.z + v.w * m.d.z;
	out.w = v.x * m.a.w + v.y * m.b.w + v.z * m.c.w + v.w * m.d.w;
}

// 0x00609CB0
void Matrix44::Identity()
{
	a.Set(1.0f, 0.0f, 0.0f, 0.0f);
	b.Set(0.0f, 1.0f, 0.0f, 0.0f);
	c.Set(0.0f, 0.0f, 1.0f, 0.0f);
	d.Set(0.0f, 0.0f, 0.0f, 1.0f);
}

// 0x00609CF0
void Matrix44::Zero()
{
	a.Zero();
	b.Zero();
	c.Zero();
	d.Zero();
}

// 0x00609D30
void Matrix44::Set(const Matrix44 &m)
{
	a.Set(m.a);
	b.Set(m.b);
	c.Set(m.c);
	d.Set(m.d);
}

// 0x00609DA0
void Matrix44::Transpose()
{
	Swap(a.y, b.x);
	Swap(a.z, c.x);
	Swap(b.z, c.y);
	Swap(a.w, d.x);
	Swap(b.w, d.y);
	Swap(c.w, d.z);
}

// 0x00609DF0
void Matrix44::FromMatrix34(const Matrix34 &m)
{
	a.Set(m.a.x, m.a.y, m.a.z, 0.0f);
	b.Set(m.b.x, m.b.y, m.b.z, 0.0f);
	c.Set(m.c.x, m.c.y, m.c.z, 0.0f);
	d.Set(m.d.x, m.d.y, m.d.z, 1.0f);
}

// 0x00609E50
void Matrix44::ToMatrix34(Matrix34 &m) const
{
	m.a.x = a.x;
	m.a.y = a.y;
	m.a.z = a.z;
	m.b.x = b.x;
	m.b.y = b.y;
	m.b.z = b.z;
	m.c.x = c.x;
	m.c.y = c.y;
	m.c.z = c.z;
	m.d.x = d.x;
	m.d.y = d.y;
	m.d.z = d.z;
}

// 0x00609EA0
Matrix44 &Matrix44::Dot(const Matrix44 &m)
{
	float ax = a.x * m.a.x + a.y * m.b.x + a.z * m.c.x + a.w * m.d.x;
	float ay = a.x * m.a.y + a.y * m.b.y + a.z * m.c.y + a.w * m.d.y;
	float az = a.x * m.a.z + a.y * m.b.z + a.z * m.c.z + a.w * m.d.z;
	float aw = a.x * m.a.w + a.y * m.b.w + a.z * m.c.w + a.w * m.d.w;
	float bx = b.x * m.a.x + b.y * m.b.x + b.z * m.c.x + b.w * m.d.x;
	float by = b.x * m.a.y + b.y * m.b.y + b.z * m.c.y + b.w * m.d.y;
	float bz = b.x * m.a.z + b.y * m.b.z + b.z * m.c.z + b.w * m.d.z;
	float bw = b.x * m.a.w + b.y * m.b.w + b.z * m.c.w + b.w * m.d.w;
	float cx = c.x * m.a.x + c.y * m.b.x + c.z * m.c.x + c.w * m.d.x;
	float cy = c.x * m.a.y + c.y * m.b.y + c.z * m.c.y + c.w * m.d.y;
	float cz = c.x * m.a.z + c.y * m.b.z + c.z * m.c.z + c.w * m.d.z;
	float cw = c.x * m.a.w + c.y * m.b.w + c.z * m.c.w + c.w * m.d.w;
	float dx = d.x * m.a.x + d.y * m.b.x + d.z * m.c.x + d.w * m.d.x;
	float dy = d.x * m.a.y + d.y * m.b.y + d.z * m.c.y + d.w * m.d.y;
	float dz = d.x * m.a.z + d.y * m.b.z + d.z * m.c.z + d.w * m.d.z;
	float dw = d.x * m.a.w + d.y * m.b.w + d.z * m.c.w + d.w * m.d.w;

	a.Set(ax, ay, az, aw);
	b.Set(bx, by, bz, bw);
	c.Set(cx, cy, cz, cw);
	d.Set(dx, dy, dz, dw);
	return *this;
}

// 0x0060A120
Matrix44 &Matrix44::Dot(const Matrix44 &m, const Matrix44 &n)
{
	FUN_00609c20(a, n.a, m);
	FUN_00609c20(b, n.b, m);
	FUN_00609c20(c, n.c, m);
	FUN_00609c20(d, n.d, m);
	return *this;
}

// 0x0060A170
Vector4 &Vector4::Dot(const Vector4 &v, const Matrix44 &m)
{
	FUN_00609c20(*this, v, m);
	return *this;
}

// 0x0060A190
void Matrix44::FastInverse(const Matrix44 &m)
{
	float x = m.d.x;
	float y = m.d.y;
	float z = m.d.z;
	float dot, t;

	t = m.a.x;
	dot = x * t;
	a.x = t;
	t = m.a.y;
	dot += y * t;
	b.x = t;
	t = m.a.z;
	dot += z * t;
	c.x = t;
	d.x = -dot;

	t = m.b.x;
	dot = x * t;
	a.y = t;
	t = m.b.y;
	dot += y * t;
	b.y = t;
	t = m.b.z;
	dot += z * t;
	c.y = t;
	d.y = -dot;

	t = m.c.x;
	dot = x * t;
	a.z = t;
	t = m.c.y;
	dot += y * t;
	b.z = t;
	t = m.c.z;
	dot += z * t;
	c.z = t;
	d.z = -dot;

	a.w = b.w = c.w = 0.0f;
	d.w = 1.0f;
}

// 0x0060A260
float Matrix44::Determinant() const
{
	return a.x * Det3x3(b.y, b.z, b.w, c.y, c.z, c.w, d.y, d.z, d.w)
		- a.y * Det3x3(b.x, b.z, b.w, c.x, c.z, c.w, d.x, d.z, d.w)
		+ a.z * Det3x3(b.x, b.y, b.w, c.x, c.y, c.w, d.x, d.y, d.w)
		- a.w * Det3x3(b.x, b.y, b.z, c.x, c.y, c.z, d.x, d.y, d.z);
}

// 0x0060AC60
float Det2x2(float ax, float ay, float bx, float by)
{
	return ax * by - ay * bx;
}

// 0x0060CA60
Matrix44 &Matrix44::MakeRotX(float angle)
{
	float cosine = cosf(angle);
	float sine = sinf(angle);

	a.Set(1.0f, 0.0f, 0.0f, 0.0f);
	b.Set(0.0f, cosine, sine, 0.0f);
	c.Set(0.0f, -sine, cosine, 0.0f);
	d.Set(0.0f, 0.0f, 0.0f, 1.0f);
	return *this;
}

// 0x0060CAB0
Matrix44 &Matrix44::MakeRotY(float angle)
{
	float cosine = cosf(angle);
	float sine = sinf(angle);

	a.Set(cosine, 0.0f, -sine, 0.0f);
	b.Set(0.0f, 1.0f, 0.0f, 0.0f);
	c.Set(sine, 0.0f, cosine, 0.0f);
	d.Set(0.0f, 0.0f, 0.0f, 1.0f);
	return *this;
}
