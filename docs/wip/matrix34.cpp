// Formulas follow OpenMM2 (GPL-3.0), code/midtown2/vector7/matrix34.cpp.
// Not exact yet, kept out of src/.
#include "vector/matrix34.h"
#include "vector/quaternion.h"

// Round 7 (10 variants): The store of b.z comes earlier here.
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

// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 9: 3 variants: none below 9 lines.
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

// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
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

// The least squares solution of x * this = v. Takes the rank of the matrix from its largest element and its cofactors.
// 20 variants. Size (869 instructions) and frame are right, 148 lines differ, 30 with registers and stack places masked. Left: four vectors
// have other places (retail: row2 and solution +0x1C, normal +0x28, result +0x34, col2 +0x40; here col2, result, normal, row2; the order of the
// declarations does not change that), and the order of the sums with normal after that: retail x, y, z for the first two, here z, y, x.
// What counted: the if chains nested, both columns set before r and m, normal used again for the last direction, and result used for p too.
// 0x00608930
Vector3 Matrix34::SolveSVD(const Vector3 &v) const
{
	int maxRow = 0;
	int maxCol = 0;
	float maxElement = 0.0f;
	if (maxElement < a.x) {
		maxElement = a.x;
		maxRow = 1;
		maxCol = 1;
	} else if (maxElement < -a.x) {
		maxElement = -a.x;
		maxRow = 1;
		maxCol = 1;
	}
	if (maxElement < a.y) {
		maxElement = a.y;
		maxRow = 1;
		maxCol = 2;
	} else if (maxElement < -a.y) {
		maxElement = -a.y;
		maxRow = 1;
		maxCol = 2;
	}
	if (maxElement < a.z) {
		maxElement = a.z;
		maxRow = 1;
		maxCol = 3;
	} else if (maxElement < -a.z) {
		maxElement = -a.z;
		maxRow = 1;
		maxCol = 3;
	}
	if (maxElement < b.x) {
		maxElement = b.x;
		maxRow = 2;
		maxCol = 1;
	} else if (maxElement < -b.x) {
		maxElement = -b.x;
		maxRow = 2;
		maxCol = 1;
	}
	if (maxElement < b.y) {
		maxElement = b.y;
		maxRow = 2;
		maxCol = 2;
	} else if (maxElement < -b.y) {
		maxElement = -b.y;
		maxRow = 2;
		maxCol = 2;
	}
	if (maxElement < b.z) {
		maxElement = b.z;
		maxRow = 2;
		maxCol = 3;
	} else if (maxElement < -b.z) {
		maxElement = -b.z;
		maxRow = 2;
		maxCol = 3;
	}
	if (maxElement < c.x) {
		maxElement = c.x;
		maxRow = 3;
		maxCol = 1;
	} else if (maxElement < -c.x) {
		maxElement = -c.x;
		maxRow = 3;
		maxCol = 1;
	}
	if (maxElement < c.y) {
		maxElement = c.y;
		maxRow = 3;
		maxCol = 2;
	} else if (maxElement < -c.y) {
		maxElement = -c.y;
		maxRow = 3;
		maxCol = 2;
	}
	if (maxElement < c.z) {
		maxElement = c.z;
		maxRow = 3;
		maxCol = 3;
	} else if (maxElement < -c.z) {
		maxElement = -c.z;
		maxRow = 3;
		maxCol = 3;
	}
	if (maxElement == 0.0f)
		return ORIGIN;

	float tolerance = maxElement * 0.0006f;
	Matrix34 cofactors;
	cofactors.a.x = b.y * c.z - b.z * c.y;
	cofactors.a.y = -(b.x * c.z - b.z * c.x);
	cofactors.a.z = b.x * c.y - b.y * c.x;
	cofactors.b.x = -(a.y * c.z - a.z * c.y);
	cofactors.b.y = a.x * c.z - a.z * c.x;
	cofactors.b.z = -(a.x * c.y - a.y * c.x);
	cofactors.c.x = a.y * b.z - a.z * b.y;
	cofactors.c.y = -(a.x * b.z - a.z * b.x);
	cofactors.c.z = a.x * b.y - a.y * b.x;

	float maxA = 0.0f;
	int maxColA = 1;
	if (maxA < cofactors.a.x) {
		maxA = cofactors.a.x;
	} else if (maxA < -cofactors.a.x) {
		maxA = -cofactors.a.x;
	}
	if (maxA < cofactors.a.y) {
		maxA = cofactors.a.y;
		maxColA = 2;
	} else if (maxA < -cofactors.a.y) {
		maxA = -cofactors.a.y;
		maxColA = 2;
	}
	if (maxA < cofactors.a.z) {
		maxA = cofactors.a.z;
		maxColA = 3;
	} else if (maxA < -cofactors.a.z) {
		maxA = -cofactors.a.z;
		maxColA = 3;
	}
	float maxB = 0.0f;
	int maxColB = 1;
	if (maxB < cofactors.b.x) {
		maxB = cofactors.b.x;
	} else if (maxB < -cofactors.b.x) {
		maxB = -cofactors.b.x;
	}
	if (maxB < cofactors.b.y) {
		maxB = cofactors.b.y;
		maxColB = 2;
	} else if (maxB < -cofactors.b.y) {
		maxB = -cofactors.b.y;
		maxColB = 2;
	}
	if (maxB < cofactors.b.z) {
		maxB = cofactors.b.z;
		maxColB = 3;
	} else if (maxB < -cofactors.b.z) {
		maxB = -cofactors.b.z;
		maxColB = 3;
	}
	float maxC = 0.0f;
	int maxColC = 1;
	if (maxC < cofactors.c.x) {
		maxC = cofactors.c.x;
	} else if (maxC < -cofactors.c.x) {
		maxC = -cofactors.c.x;
	}
	if (maxC < cofactors.c.y) {
		maxC = cofactors.c.y;
		maxColC = 2;
	} else if (maxC < -cofactors.c.y) {
		maxC = -cofactors.c.y;
		maxColC = 2;
	}
	if (maxC < cofactors.c.z) {
		maxC = cofactors.c.z;
		maxColC = 3;
	} else if (maxC < -cofactors.c.z) {
		maxC = -cofactors.c.z;
		maxColC = 3;
	}
	int maxCofactorRow = 1;
	float maxCofactor = maxA;
	if (maxCofactor < maxB) {
		maxCofactor = maxB;
		maxCofactorRow = 2;
	}
	if (maxCofactor < maxC) {
		maxCofactor = maxC;
		maxCofactorRow = 3;
	}

	float det = a.Dot(cofactors.a);
	float tolerance2 = tolerance * tolerance;
	if (fabsf(det) > tolerance2 * tolerance && fabsf(det) > maxCofactor * tolerance
		&& ((maxRow == 1 && maxB > tolerance2 && maxC > tolerance2)
			|| (maxRow == 2 && maxA > tolerance2 && maxC > tolerance2)
			|| (maxRow == 3 && maxA > tolerance2 && maxB > tolerance2))) {
		float inv = 1.0f / det;
		Vector3 result;
		result.x = cofactors.a.Dot(v) * inv;
		result.y = cofactors.b.Dot(v) * inv;
		result.z = cofactors.c.Dot(v) * inv;
		return result;
	}

	Vector3 line, result;
	if (maxCofactor > tolerance2) {
		// Two rows that are independent, and the normal of their plane.
		Vector3 row1, row2, normal;
		int col;
		if (maxCofactorRow == 1) {
			col = maxColA;
			row1.Set(b);
			row2.Set(c);
			normal.Set(cofactors.a);
		} else {
			row1.Set(a);
			if (maxCofactorRow == 2) {
				col = maxColB;
				row2.Set(c);
				normal.Set(cofactors.b);
			} else {
				row2.Set(b);
				col = maxColC;
				normal.Set(cofactors.c);
			}
		}

		result.Set(v);
		result.SubtractScaled(normal, normal.Dot(v) / normal.Mag2());

		Vector3 col1, col2;
		float r1, r2, m11, m12, m21, m22;
		if (col == 1) {
			col1.Set(a.y, b.y, c.y);
			col2.Set(a.z, b.z, c.z);
			r1 = result.y;
			r2 = result.z;
			m11 = row1.y;
			m12 = row1.z;
			m21 = row2.y;
			m22 = row2.z;
		} else {
			col1.Set(a.x, b.x, c.x);
			r1 = result.x;
			m11 = row1.x;
			m21 = row2.x;
			if (col == 2) {
				col2.Set(a.z, b.z, c.z);
				r2 = result.z;
				m12 = row1.z;
				m22 = row2.z;
			} else {
				col2.Set(a.y, b.y, c.y);
				r2 = result.y;
				m12 = row1.y;
				m22 = row2.y;
			}
		}

		float inv = 1.0f / (m11 * m22 - m12 * m21);
		float x1 = (r1 * m22 - r2 * m21) * inv;
		float x2 = (r2 * m11 - r1 * m12) * inv;
		Vector3 solution;
		if (maxCofactorRow == 1)
			solution.Set(0.0f, x1, x2);
		else if (maxCofactorRow == 2)
			solution.Set(x1, 0.0f, x2);
		else
			solution.Set(x1, x2, 0.0f);

		normal.Cross(col1, col2);
		solution.SubtractScaled(normal, normal.DotProduct(solution) / normal.Mag2());
		return solution;
	}

	// One independent row and one independent column.
	if (maxRow == 1)
		line.Set(a);
	else if (maxRow == 2)
		line.Set(b);
	else
		line.Set(c);
	result.Scale(line, line.Dot(v) / line.Mag2());

	float s;
	if (maxCol == 1) {
		line.Set(a.x, b.x, c.x);
		s = result.x;
	} else if (maxCol == 2) {
		line.Set(a.y, b.y, c.y);
		s = result.y;
	} else {
		line.Set(a.z, b.z, c.z);
		s = result.z;
	}
	result.Scale(line, s / line.Mag2());
	return result;
}
