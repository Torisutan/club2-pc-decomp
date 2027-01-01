// Not exact yet, kept out of src/.
#include "vector/matrix44.h"
#include "vector/vector3.h"

// Round 8 (7 variants): with det used for its own inverse all 16 sums have the terms of retail; 206 lines still differ, only in the order of the loads from the first fchs on.
// 0x0060A4A0
void Matrix44::Inverse()
{
	Matrix44 m;
	float det = Determinant();
	det = 1.0f / det;
	m.a.x = Det3x3(b.y, b.z, b.w, c.y, c.z, c.w, d.y, d.z, d.w) * det;
	m.b.x = -(Det3x3(b.x, b.z, b.w, c.x, c.z, c.w, d.x, d.z, d.w) * det);
	m.c.x = Det3x3(b.x, b.y, b.w, c.x, c.y, c.w, d.x, d.y, d.w) * det;
	m.d.x = -(Det3x3(b.x, b.y, b.z, c.x, c.y, c.z, d.x, d.y, d.z) * det);
	m.a.y = -(Det3x3(a.y, a.z, a.w, c.y, c.z, c.w, d.y, d.z, d.w) * det);
	m.b.y = Det3x3(a.x, a.z, a.w, c.x, c.z, c.w, d.x, d.z, d.w) * det;
	m.c.y = -(Det3x3(a.x, a.y, a.w, c.x, c.y, c.w, d.x, d.y, d.w) * det);
	m.d.y = Det3x3(a.x, a.y, a.z, c.x, c.y, c.z, d.x, d.y, d.z) * det;
	m.a.z = Det3x3(a.y, a.z, a.w, b.y, b.z, b.w, d.y, d.z, d.w) * det;
	m.b.z = -(Det3x3(a.x, a.z, a.w, b.x, b.z, b.w, d.x, d.z, d.w) * det);
	m.c.z = Det3x3(a.x, a.y, a.w, b.x, b.y, b.w, d.x, d.y, d.w) * det;
	m.d.z = -(Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, d.x, d.y, d.z) * det);
	m.a.w = -(Det3x3(a.y, a.z, a.w, b.y, b.z, b.w, c.y, c.z, c.w) * det);
	m.b.w = Det3x3(a.x, a.z, a.w, b.x, b.z, b.w, c.x, c.z, c.w) * det;
	m.c.w = -(Det3x3(a.x, a.y, a.w, b.x, b.y, b.w, c.x, c.y, c.w) * det);
	m.d.w = Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z) * det;
	Set(m);
}

// 10 variants: the structure is right (2,297 instructions in both, 7,600 of 7,648 bytes). Differs in the order of the terms of six of
// the cofactors and of the four products of the first return, and in the stack slots after that. What made the cases match: the if
// chains are nested (the else copies the first row or column, then asks again), all columns are set before r and m, m in the order of
// the rows, normal is used again for the last direction, and max stands before maxCol.
// The same for four unknowns. SolveSVD in Midtown Madness 2 is only in Matrix34, so the name is ours.
// Round 8 (5 variants): the headers have what it needs now, so it compiles at its place. Four cofactors (a.y, b.y, d.x, d.w) and the first product sum still have other orders; Dot in the result is worse (997 against 950), one vector for p and result too (973).
// 0x0060AC80
Vector4 Matrix44::SolveSVD(const Vector4 &v) const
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
	if (maxElement < a.w) {
		maxElement = a.w;
		maxRow = 1;
		maxCol = 4;
	} else if (maxElement < -a.w) {
		maxElement = -a.w;
		maxRow = 1;
		maxCol = 4;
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
	if (maxElement < b.w) {
		maxElement = b.w;
		maxRow = 2;
		maxCol = 4;
	} else if (maxElement < -b.w) {
		maxElement = -b.w;
		maxRow = 2;
		maxCol = 4;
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
	if (maxElement < c.w) {
		maxElement = c.w;
		maxRow = 3;
		maxCol = 4;
	} else if (maxElement < -c.w) {
		maxElement = -c.w;
		maxRow = 3;
		maxCol = 4;
	}
	if (maxElement < d.x) {
		maxElement = d.x;
		maxRow = 4;
		maxCol = 1;
	} else if (maxElement < -d.x) {
		maxElement = -d.x;
		maxRow = 4;
		maxCol = 1;
	}
	if (maxElement < d.y) {
		maxElement = d.y;
		maxRow = 4;
		maxCol = 2;
	} else if (maxElement < -d.y) {
		maxElement = -d.y;
		maxRow = 4;
		maxCol = 2;
	}
	if (maxElement < d.z) {
		maxElement = d.z;
		maxRow = 4;
		maxCol = 3;
	} else if (maxElement < -d.z) {
		maxElement = -d.z;
		maxRow = 4;
		maxCol = 3;
	}
	if (maxElement < d.w) {
		maxElement = d.w;
		maxRow = 4;
		maxCol = 4;
	} else if (maxElement < -d.w) {
		maxElement = -d.w;
		maxRow = 4;
		maxCol = 4;
	}
	if (maxElement == 0.0f)
		return ORIGIN4;

	float tolerance = maxElement * 0.004f;
	Matrix44 cofactors;
	cofactors.a.x = Det3x3(b.y, b.z, b.w, c.y, c.z, c.w, d.y, d.z, d.w);
	cofactors.a.y = -Det3x3(b.x, b.z, b.w, c.x, c.z, c.w, d.x, d.z, d.w);
	cofactors.a.z = Det3x3(b.x, b.y, b.w, c.x, c.y, c.w, d.x, d.y, d.w);
	cofactors.a.w = -Det3x3(b.x, b.y, b.z, c.x, c.y, c.z, d.x, d.y, d.z);
	cofactors.b.x = -Det3x3(a.y, a.z, a.w, c.y, c.z, c.w, d.y, d.z, d.w);
	cofactors.b.y = Det3x3(a.x, a.z, a.w, c.x, c.z, c.w, d.x, d.z, d.w);
	cofactors.b.z = -Det3x3(a.x, a.y, a.w, c.x, c.y, c.w, d.x, d.y, d.w);
	cofactors.b.w = Det3x3(a.x, a.y, a.z, c.x, c.y, c.z, d.x, d.y, d.z);
	cofactors.c.x = Det3x3(a.y, a.z, a.w, b.y, b.z, b.w, d.y, d.z, d.w);
	cofactors.c.y = -Det3x3(a.x, a.z, a.w, b.x, b.z, b.w, d.x, d.z, d.w);
	cofactors.c.z = Det3x3(a.x, a.y, a.w, b.x, b.y, b.w, d.x, d.y, d.w);
	cofactors.c.w = -Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, d.x, d.y, d.z);
	cofactors.d.x = -Det3x3(a.y, a.z, a.w, b.y, b.z, b.w, c.y, c.z, c.w);
	cofactors.d.y = Det3x3(a.x, a.z, a.w, b.x, b.z, b.w, c.x, c.z, c.w);
	cofactors.d.z = -Det3x3(a.x, a.y, a.w, b.x, b.y, b.w, c.x, c.y, c.w);
	cofactors.d.w = Det3x3(a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z);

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
	if (maxA < cofactors.a.w) {
		maxA = cofactors.a.w;
		maxColA = 4;
	} else if (maxA < -cofactors.a.w) {
		maxA = -cofactors.a.w;
		maxColA = 4;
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
	if (maxB < cofactors.b.w) {
		maxB = cofactors.b.w;
		maxColB = 4;
	} else if (maxB < -cofactors.b.w) {
		maxB = -cofactors.b.w;
		maxColB = 4;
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
	if (maxC < cofactors.c.w) {
		maxC = cofactors.c.w;
		maxColC = 4;
	} else if (maxC < -cofactors.c.w) {
		maxC = -cofactors.c.w;
		maxColC = 4;
	}
	float maxD = 0.0f;
	int maxColD = 1;
	if (maxD < cofactors.d.x) {
		maxD = cofactors.d.x;
	} else if (maxD < -cofactors.d.x) {
		maxD = -cofactors.d.x;
	}
	if (maxD < cofactors.d.y) {
		maxD = cofactors.d.y;
		maxColD = 2;
	} else if (maxD < -cofactors.d.y) {
		maxD = -cofactors.d.y;
		maxColD = 2;
	}
	if (maxD < cofactors.d.z) {
		maxD = cofactors.d.z;
		maxColD = 3;
	} else if (maxD < -cofactors.d.z) {
		maxD = -cofactors.d.z;
		maxColD = 3;
	}
	if (maxD < cofactors.d.w) {
		maxD = cofactors.d.w;
		maxColD = 4;
	} else if (maxD < -cofactors.d.w) {
		maxD = -cofactors.d.w;
		maxColD = 4;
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
	if (maxCofactor < maxD) {
		maxCofactor = maxD;
		maxCofactorRow = 4;
	}

	float det = a.Dot(cofactors.a);
	float tolerance3 = tolerance * tolerance * tolerance;
	if (fabsf(det) > tolerance3 * tolerance && fabsf(det) > maxCofactor * tolerance
		&& ((maxRow == 1 && maxB > tolerance3 && maxC > tolerance3 && maxD > tolerance3)
			|| (maxRow == 2 && maxA > tolerance3 && maxC > tolerance3 && maxD > tolerance3)
			|| (maxRow == 3 && maxA > tolerance3 && maxB > tolerance3 && maxD > tolerance3)
			|| (maxRow == 4 && maxA > tolerance3 && maxB > tolerance3 && maxC > tolerance3))) {
		float inv = 1.0f / det;
		Vector4 result;
		result.x = (cofactors.a.x * v.x + cofactors.a.y * v.y + cofactors.a.z * v.z + cofactors.a.w * v.w) * inv;
		result.y = (cofactors.b.x * v.x + cofactors.b.y * v.y + cofactors.b.z * v.z + cofactors.b.w * v.w) * inv;
		result.z = (cofactors.c.x * v.x + cofactors.c.y * v.y + cofactors.c.z * v.z + cofactors.c.w * v.w) * inv;
		result.w = (cofactors.d.x * v.x + cofactors.d.y * v.y + cofactors.d.z * v.z + cofactors.d.w * v.w) * inv;
		return result;
	}

	if (maxCofactor > tolerance3) {
		// Three rows that are independent, and the normal of their space.
		Vector4 row1, row2, row3, normal;
		int col;
		if (maxCofactorRow == 1) {
			col = maxColA;
			row1.Set(b);
			row2.Set(c);
			row3.Set(d);
			normal.Set(cofactors.a);
		} else {
			row1.Set(a);
			if (maxCofactorRow == 2) {
				col = maxColB;
				row2.Set(c);
				row3.Set(d);
				normal.Set(cofactors.b);
			} else {
				row2.Set(b);
				if (maxCofactorRow == 3) {
					col = maxColC;
					row3.Set(d);
					normal.Set(cofactors.c);
				} else {
					row3.Set(c);
					col = maxColD;
					normal.Set(cofactors.d);
				}
			}
		}

		Vector4 p;
		p.Set(v);
		p.SubtractScaled(normal, normal.Dot(v) / normal.Mag3Squared());

		Vector4 col1, col2, col3;
		float r1, r2, r3, m11, m12, m13, m21, m22, m23, m31, m32, m33;
		if (col == 1) {
			col1.Set(a.y, b.y, c.y, d.y);
			col2.Set(a.z, b.z, c.z, d.z);
			col3.Set(a.w, b.w, c.w, d.w);
			r1 = p.y;
			r2 = p.z;
			r3 = p.w;
			m11 = row1.y;
			m12 = row1.z;
			m13 = row1.w;
			m21 = row2.y;
			m22 = row2.z;
			m23 = row2.w;
			m31 = row3.y;
			m32 = row3.z;
			m33 = row3.w;
		} else {
			col1.Set(a.x, b.x, c.x, d.x);
			r1 = p.x;
			m11 = row1.x;
			m21 = row2.x;
			m31 = row3.x;
			if (col == 2) {
				col2.Set(a.z, b.z, c.z, d.z);
				col3.Set(a.w, b.w, c.w, d.w);
				r2 = p.z;
				r3 = p.w;
				m12 = row1.z;
				m13 = row1.w;
				m22 = row2.z;
				m23 = row2.w;
				m32 = row3.z;
				m33 = row3.w;
			} else {
				col2.Set(a.y, b.y, c.y, d.y);
				r2 = p.y;
				m12 = row1.y;
				m22 = row2.y;
				m32 = row3.y;
				if (col == 3) {
					col3.Set(a.w, b.w, c.w, d.w);
					r3 = p.w;
					m13 = row1.w;
					m23 = row2.w;
					m33 = row3.w;
				} else {
					col3.Set(a.z, b.z, c.z, d.z);
					r3 = p.z;
					m13 = row1.z;
					m23 = row2.z;
					m33 = row3.z;
				}
			}
		}

		float inv = 1.0f / Det3x3(m11, m12, m13, m21, m22, m23, m31, m32, m33);
		float x1 = (r1 * Det2x2(m22, m23, m32, m33) - r2 * Det2x2(m21, m23, m31, m33) + r3 * Det2x2(m21, m22, m31, m32)) * inv;
		// The original has the signs of this one the wrong way round.
		float x2 = (r1 * Det2x2(m12, m13, m32, m33) - r2 * Det2x2(m11, m13, m31, m33) + r3 * Det2x2(m11, m12, m31, m32)) * inv;
		float x3 = (r1 * Det2x2(m12, m13, m22, m23) - r2 * Det2x2(m11, m13, m21, m23) + r3 * Det2x2(m11, m12, m21, m22)) * inv;
		Vector4 result;
		if (maxCofactorRow == 1)
			result.Set(0.0f, x1, x2, x3);
		else if (maxCofactorRow == 2)
			result.Set(x1, 0.0f, x2, x3);
		else if (maxCofactorRow == 3)
			result.Set(x1, x2, 0.0f, x3);
		else
			result.Set(x1, x2, x3, 0.0f);

		// Makes the three columns perpendicular, then finds a direction that is perpendicular to all of them.
		float inv1 = 1.0f / col1.Mag3Squared();
		col2.SubtractScaled(col1, col2.Dot(col1) * inv1);
		col3.SubtractScaled(col1, col3.Dot(col1) * inv1);
		float inv2 = 1.0f / col2.Mag3Squared();
		col3.SubtractScaled(col2, col3.Dot(col2) * inv2);
		normal.Set(1.0f, 1.0f, 1.0f, 1.0f);
		normal.SubtractScaled(col3, normal.Dot(col3) / col3.Mag3Squared());
		normal.SubtractScaled(col2, normal.Dot(col2) * inv2);
		normal.SubtractScaled(col1, normal.Dot(col1) * inv1);
		result.SubtractScaled(normal, normal.Dot(result) / normal.Mag3Squared());
		return result;
	}

	// One independent row and one independent column.
	Vector4 line, result;
	if (maxRow == 1)
		line.Set(a);
	else if (maxRow == 2)
		line.Set(b);
	else if (maxRow == 3)
		line.Set(c);
	else
		line.Set(d);
	result.Scale(line, line.Dot(v) / line.Mag3Squared());

	float s;
	if (maxCol == 1) {
		line.Set(a.x, b.x, c.x, d.x);
		s = result.x;
	} else if (maxCol == 2) {
		line.Set(a.y, b.y, c.y, d.y);
		s = result.y;
	} else if (maxCol == 3) {
		line.Set(a.z, b.z, c.z, d.z);
		s = result.z;
	} else {
		line.Set(a.w, b.w, c.w, d.w);
		s = result.w;
	}
	result.Scale(line, s / line.Mag3Squared());
	return result;
}
