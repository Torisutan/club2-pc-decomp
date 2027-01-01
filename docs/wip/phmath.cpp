// Not exact yet, from src/age/ph/phmath.cpp.
#include "ph/phmath.h"

// 7 variants. Operand order in the cross products, and the compiler merges less of the two branches.
// Round 8 (2 variants): a.Set(a % b) 51, one Cross after the if 45, in place of 35.
// 0x005CE950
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

// 10 variants. Order on the FPU stack of the two dot products.
// 0x005CEAE0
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

// Other stack slots, and retail computes the sine of angle first. 8 variants.
// Round 8 (2 variants): 6 lines apart from stack slots. "r2 - discriminant" or the sine in r make it worse (129).
// 0x005CECD0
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

// 0x005CF1A0, 9 variants, 581 of 582 instructions: it belongs at the end of the file. Three things differ: the order in which high and
// low are loaded at two places, and the jump at the end of the second while loop, where the original has its own copy of factor = 0,
// rest = 0. The size is then 1808 instead of 1824 because of the alignment.
// Finds factors for the vectors that make their sum zero, where the sum of the products with the values is the one that is asked for.
// Returns false if it finds none. The names of the arguments are ours.
// Round 7 (10 variants): With high = order[skipHigh] and the line next to it swapped 5 lines in place of 9.
// 0x005CF1A0
bool FUN_005cf1a0(const float *values, float sum, int count, float *factors, const Vector3 *vectors, Vector3 *total)
{
	int order[64];
	FUN_005cef20(values, order, count);
	bool isEven = count % 2 == 0;
	int skipLow = 0;
	int skipHigh = 0;
	bool isZero = sum == 0.0f;
	for (;;) {
		int high, low;
		int index;
		float factor, rest, scale;
		if (!isZero) {
			bool isPositive = sum > 0.0f;
			if (isPositive == isEven) {
				high = order[skipHigh];
				low = order[count - skipLow - 1];
			} else {
				low = order[skipLow];
				high = order[count - skipHigh - 1];
			}
			float first, second;
			if (isPositive) {
				first = 1.0f;
				second = -1.0f;
			} else {
				first = -1.0f;
				second = 1.0f;
			}
			for (int i = 0, j = count - 1; i <= j; i++, j--) {
				index = order[i];
				while ((index == low || index == high) && i <= j)
					index = order[++i];
				if (i <= j)
					factors[index] = first;
				index = order[j];
				while ((index == low || index == high) && i < j)
					index = order[--j];
				if (i < j || (i == j && !isPositive))
					factors[index] = second;
			}
			float product;
			if (isEven) {
				factor = 1.0f;
				product = 0.0f;
				rest = 0.0f;
			} else {
				factor = -1.0f;
				product = -values[low];
				rest = 1.0f;
			}
			product += (values[high] - values[low]) * factor;
			for (int k = 0; k < count; k++) {
				if (k != low && k != high)
					product += factors[k] * values[k];
			}
			scale = sum / product;
		} else {
			high = order[skipHigh];
			if (isEven) {
				int step = 1;
				int i = skipHigh + 1;
				low = order[i];
				float difference = fabsf(values[low] - values[high]);
				while ((difference < 1e-6f || difference < fabsf(values[high]) * 0.01f) && i < count) {
					step++;
					i++;
					if (i < count) {
						low = order[skipHigh + step];
						difference = fabsf(values[low] - values[high]);
					}
				}
				if (skipHigh + step >= count)
					return false;
				for (i = 0; i < count;) {
					index = order[i];
					while ((index == low || index == high) && i < count)
						index = order[++i];
					if (i < count) {
						factors[index] = 1.0f;
						index = order[++i];
					}
					while ((index == low || index == high) && i < count)
						index = order[++i];
					if (i < count) {
						factors[index] = -1.0f;
						i++;
					}
				}
				factor = 0.0f;
				rest = 0.0f;
			} else {
				if (count - skipLow - 1 <= skipHigh)
					return false;
				low = order[count - skipLow - 1];
				for (int i = 0, j = count - 1; i <= j; i++, j--) {
					index = order[i];
					while ((index == low || index == high) && i <= j)
						index = order[++i];
					if (i <= j)
						factors[index] = 1.0f;
					index = order[j];
					while ((index == low || index == high) && i < j)
						index = order[--j];
					if (i < j)
						factors[index] = -1.0f;
				}
				factor = values[low];
				rest = 1.0f;
			}
			float size = 0.0f;
			for (int k = 0; k < count; k++) {
				size += fabsf(values[k]);
				if (k != low && k != high)
					factor -= factors[k] * values[k];
			}
			factor /= values[high] - values[low];
			scale = size * 0.1f / count;
		}
		factors[high] = factor;
		factors[low] = -factor - rest;
		int i;
		for (i = 0; i < count; i++)
			factors[i] *= scale;
		if (!vectors)
			return true;
		total->Zero();
		for (i = 0; i < count; i++)
			total->AddScaled(vectors[i], factors[i]);
		float tolerance = 0.001f;
		if (fabsf(scale) > 1.0f)
			tolerance = fabsf(scale) * 0.001f;
		if (fabsf(total->x) > tolerance || fabsf(total->y) > tolerance || fabsf(total->z) > tolerance)
			return true;
		if (!isZero && isEven) {
			skipHigh++;
			if (skipHigh > count - 1)
				return false;
		} else {
			if (skipLow == skipHigh) {
				skipLow++;
				skipHigh = 0;
			} else if (skipLow == skipHigh + 1) {
				skipLow = 0;
				skipHigh++;
			} else if (skipLow < skipHigh) {
				skipLow++;
			} else {
				skipHigh++;
			}
			if (skipHigh + skipLow >= count)
				return false;
		}
	}
}

// 10 variants (limit; a Vector2 for otherX and otherY gives the same code), 555 of 557 instructions: it belongs after 0x005CF1A0. The structure is the same. The frame of the original is
// 8 bytes larger: otherX and otherY have stack slots that are set to 0 and loaded again before the loop over the points, and groupX and
// groupY stay on the FPU stack a little longer. One register differs after that.
// Finds the forces at some points whose sum is zero and whose moments are the ones that are asked for. A force can not be below zero
// (by more than the tolerance) where the limit is above zero, and not above it where the limit is negative. For three points it solves
// the equations; for more it gives all points with a negative limit one force, tries groups of up to three of the others with a second
// force, and the rest gets a third one. Returns false if it finds none. The names of the arguments are ours.
// 0x005CF8C0
bool FUN_005cf8c0(const float *xs, float totalX, const float *ys, float totalY, int count, float *forces, float tolerance,
	const float *limits)
{
	if (count == 3) {
		Matrix34 matrix;
		matrix.a.Set(xs[0], ys[0], 1.0f);
		matrix.b.Set(xs[1], ys[1], 1.0f);
		matrix.c.Set(xs[2], ys[2], 1.0f);
		Vector3 total(totalX, totalY, 0.0f);
		Vector3 solution = matrix.SolveSVD(total);
		forces[0] = solution.x;
		forces[1] = solution.y;
		forces[2] = solution.z;
		for (int i = 0; i < 3; i++) {
			if ((forces[i] + tolerance) * limits[i] <= 0.0f)
				return false;
		}
		return true;
	}
	float negativeForce = 0.0f;
	float otherForce = 0.0f;
	float groupForce = 0.0f;
	float negativeX = 0.0f;
	float negativeY = 0.0f;
	int numNegative = 0;
	int i;
	for (i = 0; i < count; i++) {
		if (limits[i] < 0.0f) {
			numNegative++;
			negativeX += xs[i];
			negativeY += ys[i];
		}
	}
	int group[3];
	int numOthers = -1;
	int maxGroup = count - numNegative > 3 ? 3 : count - numNegative;
	bool isFound = false;
	for (int size = 1; size <= maxGroup && !isFound; size++) {
		int j;
		int point = 0;
		for (j = 0; j < size; j++) {
			while (limits[point] < 0.0f)
				point++;
			group[j] = point++;
		}
		bool hasNext = true;
		float invSize = 1.0f / size;
		float negativeShare = numNegative * invSize;
		do {
			float groupX = 0.0f;
			float groupY = 0.0f;
			float otherX = 0.0f;
			float otherY = 0.0f;
			numOthers = 0;
			for (i = 0; i < count; i++) {
				if (limits[i] < 0.0f)
					continue;
				bool isInGroup = false;
				for (j = 0; j < size; j++) {
					if (group[j] == i) {
						isInGroup = true;
						break;
					}
				}
				if (!isInGroup) {
					numOthers++;
					otherX += xs[i];
					otherY += ys[i];
				} else {
					groupX += xs[i];
					groupY += ys[i];
				}
			}
			float otherShare = numOthers * invSize;
			float d = otherY - otherShare * groupY;
			float a = negativeX - negativeShare * groupX;
			float b = otherX - otherShare * groupX;
			negativeForce = a * d - (negativeY - negativeShare * groupY) * b;
			if (fabsf(negativeForce) > 1e-6f) {
				negativeForce = (d * totalX - b * totalY) / negativeForce;
				if (negativeForce < -tolerance) {
					otherForce = b;
					if (fabsf(otherForce) > 1e-6f) {
						otherForce = (totalX - a * negativeForce) / otherForce;
						if (otherForce > -tolerance) {
							groupForce = -(negativeShare * negativeForce) - otherShare * otherForce;
							if (groupForce > -tolerance) {
								isFound = true;
								break;
							}
						}
					}
				}
			}
			for (int k = size - 1; k >= 0; k--) {
				int last = count - size + k;
				if (group[k] < last) {
					int next = group[k] + 1;
					while (limits[next] < 0.0f && next < last)
						next++;
					if (next < last || (next == last && !(limits[next] < 0.0f))) {
						group[k] = next;
						for (j = k + 1; j < size; j++) {
							group[j] = group[j - 1] + 1;
							if (group[j] >= count)
								hasNext = false;
							while (hasNext && limits[group[j]] < 0.0f) {
								if (++group[j] >= count)
									hasNext = false;
							}
						}
						break;
					}
				}
				if (k > 0) {
					group[k] = group[k - 1] + 1;
					while (limits[group[k]] < 0.0f)
						group[k]++;
					for (j = k + 1; j < size; j++) {
						group[j] = group[j - 1] + 1;
						while (limits[group[j]] < 0.0f) {
							group[j]++;
							if (group[j] >= count)
								hasNext = false;
						}
					}
				} else {
					hasNext = false;
				}
			}
		} while (hasNext);
	}
	if (isFound) {
		int groupSize = count - numOthers - numNegative;
		for (i = 0; i < count; i++) {
			if (limits[i] < 0.0f) {
				forces[i] = negativeForce;
			} else {
				bool isInGroup = false;
				for (int j = 0; j < groupSize; j++) {
					if (i == group[j])
						isInGroup = true;
				}
				if (!isInGroup)
					forces[i] = otherForce;
				else
					forces[i] = groupForce;
			}
		}
		return true;
	}
	return false;
}
