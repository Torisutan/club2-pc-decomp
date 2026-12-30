#ifndef VECTOR_VECTOR4_H
#define VECTOR_VECTOR4_H

class Matrix44;

class Vector4 {
public:
	float x, y, z, w;

	void Set(float X, float Y, float Z, float W) { x = X; y = Y; z = Z; w = W; }
	void Set(const Vector4 &v) { x = v.x; y = v.y; z = v.z; w = v.w; }
	void Zero() { x = y = z = w = 0.0f; }
	Vector4 &Dot(const Vector4 &v, const Matrix44 &m);
};

#endif
