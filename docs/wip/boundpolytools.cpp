// Not exact yet, from src/age/ph/boundpolytools.cpp.

// The two lines that are closest between two edges: where they are on each, and how far apart. Our names.
// 0x005BD9D0: 10 variants, the right size. Only the order of the terms of the five Dot() differs: retail has z, x, y or x, z, y, ours z, y, x.
void FUN_005bd9d0(const Vector3 &startA, const Vector3 &endA, const Vector3 &directionA, const Vector3 &startB, const Vector3 &endB,
	const Vector3 &directionB, Vector3 &normal, Vector3 &positionA, Vector3 &positionB, float *distance, bool *isHit)
{
	normal.Cross(directionA, directionB);
	float length2 = normal.Mag2();
	if (length2 > 1e-12f) {
		Vector3 offset(startA);
		offset.Subtract(startB);
		normal.Scale(1.0f / sqrtf(length2));
		*distance = offset.Dot(normal);
		if (*distance < 0.0f) {
			*distance = -*distance;
			normal.Negate();
		}
		Vector3 across(normal);
		across.Cross(directionB);
		float d0 = offset.Dot(across);
		Vector3 endOffset(endA);
		endOffset.Subtract(startB);
		float d1 = endOffset.Dot(across);
		if (IsSimilar(d0, d1)) {
			*isHit = false;
			return;
		}
		float difference = d1 - d0;
		if (fabsf(difference) > 1e-12f) {
			positionA.Scale(startA, d1);
			positionA.SubtractScaled(endA, d0);
			positionA.Scale(1.0f / difference);
		} else {
			positionA.Average(startA, endA);
		}
		Vector3 acrossA;
		acrossA.Cross(normal, directionA);
		d0 = -offset.Dot(acrossA);
		Vector3 endOffsetB;
		endOffsetB.Subtract(endB, startA);
		d1 = endOffsetB.Dot(acrossA);
		if (IsSimilar(d0, d1)) {
			*isHit = false;
			return;
		}
		difference = d1 - d0;
		if (fabsf(difference) > 1e-12f) {
			positionB.Scale(startB, d1);
			positionB.SubtractScaled(endB, d0);
			positionB.Scale(1.0f / difference);
		} else {
			positionB.Average(startB, endB);
		}
		*isHit = true;
	} else {
		*isHit = false;
	}
}
