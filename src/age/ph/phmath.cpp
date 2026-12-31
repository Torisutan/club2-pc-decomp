// Mathematics for the physics library. The file name and all names here are ours.
#include "ph/phmath.h"
#include "vector/mathutil.h"

// 0x005CE800
Matrix34 FUN_005ce800(const Vector3 &position, const Vector3 &rotation)
{
	Matrix34 matrix;
	matrix.Identity();
	float angle2 = rotation.Mag2();
	if (angle2 > 0.0f) {
		float angle = sqrtf(angle2);
		Vector3 axis(rotation);
		float scale = 1.0f / angle;
		axis.x *= scale;
		axis.y *= scale;
		axis.z *= scale;
		matrix.RotateUnitAxis(axis, angle);
	}
	matrix.d.Set(position);
	return matrix;
}

// 0x005CEB90
float FUN_005ceb90(float x)
{
	if (x > 0.0f)
		return powf(x, 1.0f / 3.0f);
	if (x < 0.0f)
		return -powf(-x, 1.0f / 3.0f);
	return 0.0f;
}

// 0x005CEBE0
float FUN_005cebe0(float y, float x)
{
	if (x > 0.0f)
		return atanf(y / x);
	if (x < 0.0f)
		return 3.14159265f - atanf(-(y / x));
	if (y > 0.0f)
		return 3.14159265f / 2;
	return -3.14159265f / 2;
}

// 0x005CEC40
int FUN_005cec40(float b, float c, float *first, float *second, float tolerance)
{
	tolerance *= c;
	float discriminant = b * b * 0.25f - c;
	if (discriminant > tolerance) {
		float root = sqrtf(discriminant);
		float middle = b * -0.5f;
		if (first)
			*first = middle - root;
		if (second)
			*second = middle + root;
		return 2;
	}
	if (discriminant >= -tolerance) {
		if (first)
			*first = b * -0.5f;
		return 1;
	}
	return 0;
}

// 0x005CEF20
void FUN_005cef20(const float *values, int *order, int count)
{
	for (int i = 0; i < count; i++)
		order[i] = -1;
	for (int n = 0; n < count; n++) {
		float max = -FLT_MAX;
		int best = -1;
		for (int i = 0; i < count; i++) {
			bool isUsed = false;
			for (int j = 0; j < n; j++) {
				if (order[j] == i) {
					isUsed = true;
					break;
				}
			}
			if (!isUsed && values[i] > max) {
				best = i;
				max = values[i];
			}
		}
		order[n] = best;
	}
}

// 0x005CEF90
bool FUN_005cef90(float a1, float b1, float c1, float a2, float b2, float c2, float *x, float *y)
{
	float determinant = a1 * b2 - b1 * a2;
	float epsilon = Max(1e-12f, Max(Max(a1, b1, c1), Max(a2, b2, c2)) * 1e-6f);
	if (fabsf(determinant) > epsilon) {
		float scale = 1.0f / determinant;
		*x = (b1 * c2 - c1 * b2) * scale;
		*y = (c1 * a2 - a1 * c2) * scale;
		return true;
	}
	if (fabsf(a1 * c2 - c1 * a2) < epsilon) {
		float sum = a1 + b1;
		if (fabsf(sum) > epsilon) {
			*x = -(c1 / sum);
			*y = *x;
			return true;
		}
		sum = a2 + b2;
		if (fabsf(sum) > epsilon) {
			*x = -(c2 / sum);
			*y = *x;
			return true;
		}
		if (fabsf(a1) > epsilon) {
			*y = -(c1 / a1);
			*x = *y * 2.0f;
			return true;
		}
		if (fabsf(a2) > epsilon) {
			*y = -(c2 / a2);
			*x = *y * 2.0f;
			return true;
		}
	}
	return false;
}
