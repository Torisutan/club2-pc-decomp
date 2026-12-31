#ifndef VECTOR_VECTOR4_H
#define VECTOR_VECTOR4_H

#include "vector/vector3.h"

class Matrix44;

class Vector4 {
public:
	float x, y, z, w;

	Vector4() {}
	Vector4(float X, float Y, float Z, float W) : x(X), y(Y), z(Z), w(W) {}
	Vector4(const Vector4 &v) : x(v.x), y(v.y), z(v.z), w(v.w) {}

	void Set(float X, float Y, float Z, float W) { x = X; y = Y; z = Z; w = W; }
	void Set(const Vector4 &v) { x = v.x; y = v.y; z = v.z; w = v.w; }
	void Set(const Vector3 &v, float W) { x = v.x; y = v.y; z = v.z; w = W; }
	void Set(float s) { x = y = z = w = s; }
	void Zero() { x = y = z = w = 0.0f; }
	bool IsEqual(const Vector4 &v) const { return x == v.x && y == v.y && z == v.z && w == v.w; }
	void Add(const Vector4 &v) { x += v.x; y += v.y; z += v.z; w += v.w; }
	void Scale(float s) { x *= s; y *= s; z *= s; w *= s; }
	void Scale(const Vector4 &v, float s) { x = v.x * s; y = v.y * s; z = v.z * s; w = v.w * s; }
	void Lerp(float t, const Vector4 &a, const Vector4 &b)
	{
		x = (b.x - a.x) * t + a.x;
		y = (b.y - a.y) * t + a.y;
		z = (b.z - a.z) * t + a.z;
		w = (b.w - a.w) * t + a.w;
	}
	Vector4 &Dot(const Vector4 &v, const Matrix44 &m);
	// A plane: the normal in x, y, z and its product with a point on the plane in w.
	void ComputePlane(const Vector3 &a, const Vector3 &b, const Vector3 &c);
	void ComputePlane(const Vector3 &point, const Vector3 &normal);
};

#endif
