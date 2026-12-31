// Not exact yet, from src/age/ph/phmath.cpp.
#include "ph/phmath.h"

// 0x005CE950: 7 variants. Operand order in the cross products, and the compiler merges less of the two branches.
void FUN_005ce950(const Vector3 &start, const Vector3 &end, Matrix34 &matrix, Vector3 &direction, float *length)
{
	matrix.d.x = (start.x + end.x) * 0.5f;
	matrix.d.y = (start.y + end.y) * 0.5f;
	matrix.d.z = (start.z + end.z) * 0.5f;
	direction.Subtract(end, start);
	*length = direction.Mag2();
	if (*length > 0.0f) {
		*length = sqrtf(*length);
		matrix.b.Scale(direction, 1.0f / *length);
		if (fabsf(matrix.b.x) < 0.9f) {
			matrix.a.Set(1.0f - matrix.b.x * matrix.b.x, -(matrix.b.y * matrix.b.x), -(matrix.b.z * matrix.b.x));
			matrix.a.Normalize();
			matrix.c.Cross(matrix.a, matrix.b);
		} else {
			matrix.a.Set(-(matrix.b.x * matrix.b.y), 1.0f - matrix.b.y * matrix.b.y, -(matrix.b.z * matrix.b.y));
			matrix.a.Normalize();
			matrix.c.Cross(matrix.a, matrix.b);
		}
	} else {
		matrix.Identity3x3();
	}
}

// 0x005CEAE0: 10 variants. Order on the FPU stack of the two dot products.
bool FUN_005ceae0(const Vector3 *vertices)
{
	bool isAcute = true;
	Vector3 side;
	side.Subtract(vertices[1], vertices[0]);
	Vector3 other;
	other.Subtract(vertices[2], vertices[0]);
	if (side.Dot(other) < 0.0f) {
		isAcute = false;
	} else {
		Vector3 back;
		back.Negate(side);
		other.Subtract(vertices[2], vertices[1]);
		if (back.Dot(other) < 0.0f)
			isAcute = false;
	}
	return isAcute;
}

// 0x005CECD0: other stack slots, and retail computes the sine of angle first. 8 variants.
int FUN_005cecd0(float b, float c, float d, float *first, float *second, float *third, float tolerance)
{
	float q = c * (1.0f / 3.0f) - b * b * (1.0f / 9.0f);
	float r = b * c * (1.0f / 6.0f) - d * 0.5f - b * b * b * 0.037037f;
	float r2 = r * r;
	float discriminant = q * q * q + r2;
	float limit = r2 * tolerance;
	if (discriminant > limit) {
		float root = sqrtf(discriminant);
		if (first)
			*first = FUN_005ceb90(r + root) - b * (1.0f / 3.0f) + FUN_005ceb90(r - root);
		return 1;
	}
	float shift = b * (-1.0f / 3.0f);
	if (discriminant >= -limit) {
		if (r == 0.0f) {
			if (first)
				*first = shift;
			return 1;
		}
		float root = FUN_005ceb90(r);
		if (first)
			*first = root + root + shift;
		if (second)
			*second = shift - root;
		return 2;
	}
	if (r == 0.0f) {
		if (first)
			*first = shift;
		float root = FUN_005ceb90(sqrtf(-discriminant)) * 1.7320508f;
		if (second)
			*second = shift - root;
		if (third)
			*third = root + shift;
		return 3;
	}
	float angle = FUN_005cebe0(sqrtf(-discriminant), r) * (1.0f / 3.0f);
	float sine = sinf(angle);
	float size = FUN_005ceb90(sqrtf(r * r - discriminant));
	float real = cosf(angle) * size;
	float imaginary = size * sine * 1.7320508f;
	if (first)
		*first = real + real + shift;
	if (second)
		*second = shift - real - imaginary;
	if (third)
		*third = shift - real + imaginary;
	return 3;
}
