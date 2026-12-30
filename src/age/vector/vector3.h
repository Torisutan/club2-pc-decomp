#ifndef VECTOR_VECTOR3_H
#define VECTOR_VECTOR3_H

#include <math.h>

#define PI 3.1415927f

class Matrix34;
class Vector2;

// The rows of a 3x3 matrix.
inline float Det3x3(float ax, float ay, float az, float bx, float by, float bz, float cx, float cy, float cz)
{
	return ax * by * cz + ay * bz * cx + az * bx * cy
		- ax * bz * cy - ay * bx * cz - az * by * cx;
}

inline float Mag2(float x, float y, float z)
{
	return x * x + y * y + z * z;
}

class Vector3 {
public:
	float x, y, z;

	Vector3() {}
	Vector3(float X, float Y, float Z) : x(X), y(Y), z(Z) {}

	void Set(float X, float Y, float Z) { x = X; y = Y; z = Z; }
	void Zero() { x = y = z = 0.0f; }
	void Set(const Vector3 &v) { x = v.x; y = v.y; z = v.z; }
	void Add(const Vector3 &v) { x += v.x; y += v.y; z += v.z; }
	void Add(const Vector3 &a, const Vector3 &b) { x = a.x + b.x; y = a.y + b.y; z = a.z + b.z; }
	void Average(const Vector3 &a, const Vector3 &b) { x = (a.x + b.x) * 0.5f; y = (a.y + b.y) * 0.5f; z = (a.z + b.z) * 0.5f; }
	void Subtract(const Vector3 &v) { x -= v.x; y -= v.y; z -= v.z; }
	void Subtract(const Vector3 &a, const Vector3 &b) { x = a.x - b.x; y = a.y - b.y; z = a.z - b.z; }
	void Negate() { x = -x; y = -y; z = -z; }
	void Negate(const Vector3 &v) { x = -v.x; y = -v.y; z = -v.z; }
	void Abs(const Vector3 &v) { x = fabsf(v.x); y = fabsf(v.y); z = fabsf(v.z); }
	void Scale(float s) { x *= s; y *= s; z *= s; }
	void Scale(const Vector3 &v, float s) { x = v.x * s; y = v.y * s; z = v.z * s; }
	void InvScale(float s) { Scale(1.0f / s); }
	void AddScaled(const Vector3 &v, float s) { x += v.x * s; y += v.y * s; z += v.z * s; }
	void AddScaled(const Vector3 &a, const Vector3 &b, float s) { x = a.x + b.x * s; y = a.y + b.y * s; z = a.z + b.z * s; }
	void SubtractScaled(const Vector3 &v, float s) { x -= v.x * s; y -= v.y * s; z -= v.z * s; }
	void Cross(const Vector3 &a, const Vector3 &b)
	{
		x = a.y * b.z - a.z * b.y;
		y = a.z * b.x - a.x * b.z;
		z = a.x * b.y - a.y * b.x;
	}
	void Cross(const Vector3 &v)
	{
		float tx = y * v.z - z * v.y;
		float ty = z * v.x - x * v.z;
		z = x * v.y - y * v.x;
		x = tx;
		y = ty;
	}
	float CrossY(const Vector3 &v) const { return z * v.x - x * v.z; }
	float CrossZ(const Vector3 &v) const { return x * v.y - y * v.x; }
	void Dot3x3(const Vector3 &v, const Matrix34 &m);
	void Dot3x3Transpose(const Vector3 &v, const Matrix34 &m);
	void Dot3x3Transpose(const Matrix34 &m);
	void DotTranspose(const Vector3 &v, const Matrix34 &m);
	float Dot(const Vector3 &v) const { return x * v.x + y * v.y + z * v.z; }
	float Mag2() const { return Dot(*this); }
	float InvMag() const { float mag2 = Mag2(); return mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f; }
	void Normalize() { Scale(InvMag()); }
	void Normalize(const Vector3 &v) { Scale(v, v.InvMag()); }

	bool Approach(const Vector3 &goal, float rate, float seconds);
	void GetVector2(int axes, Vector2 &v) const;
	void RotateX(float angle);
	void RotateY(float angle);
	void RotateZ(float angle);
	float Angle(const Vector3 &v) const;
	void FUN_00609b80(const Vector3 &v);
	void Print(const char *caption, bool newLine) const;
};

#endif
