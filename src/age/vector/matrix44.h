#ifndef VECTOR_MATRIX44_H
#define VECTOR_MATRIX44_H

#include "vector/vector4.h"

class Matrix34;

// A 4x4 matrix with the axes as rows.
class Matrix44 {
public:
	Vector4 a, b, c, d;

	void Identity();
	void Zero();
	void Set(const Matrix44 &m);
	void Transpose();
	void FromMatrix34(const Matrix34 &m);
	void ToMatrix34(Matrix34 &m) const;
	Matrix44 &Dot(const Matrix44 &m);
	Matrix44 &Dot(const Matrix44 &m, const Matrix44 &n);
	void FastInverse(const Matrix44 &m);
	float Determinant() const;
	void Inverse();
	Matrix44 &MakeRotX(float angle);
	Matrix44 &MakeRotY(float angle);
};

#endif
