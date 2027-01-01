// Not exact yet, from src/age/ph/boundpolytools.cpp.
#include "ph/intersection.h"
#include "ph/swap.h"
#include "ph/tolerance.h"

bool IsSimilar(const float &a, const float &b);

// Limit reached. Frame right, 28 lines: the order of the terms of the five Dot(): the original has z, x, y or x, z, y, ours z, y, x.
// The two lines that are closest between two edges: where they are on each, and how far apart. Our names.
// 0x005BD9D0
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

// Limit reached. The registers and offsets differ: the original sets the two flags of the last intersection directly in memory.
// 0x005BDF30
void MakeBsInside(phEdgeIntersection *intersections, int count)
{
	for (int i = 0; i < count; i++) {
		phEdgeIntersection &intersection = intersections[i];
		intersection.Unknown90_3 = false;
		intersection.NeedsH = false;
		intersection.Unknown90_5 = false;
		intersection.Unknown90_6 = false;
		intersection.Unknown90_7 = false;
		intersection.Unknown91_0 = false;
		intersection.Unknown68 = FLT_MAX;
		intersection.Unknown6C = -1;
		if (intersection.IsInterior) {
			intersection.Unknown90_3 = true;
		} else {
			if (!intersection.IsFront) {
				intersection.IsFront = true;
				Swap(intersection.Vertex1, intersection.Vertex2);
				Swap(intersection.StartPos, intersection.EndPos);
				intersection.Distance = 1.0f - intersection.Distance;
			}
			if (i > 0) {
				phEdgeIntersection &last = intersections[i - 1];
				if (last.Edge == intersection.Edge && last.Vertex2 == intersection.Vertex1) {
					if (1.03f - last.Distance < intersection.Distance) {
						last.Unknown90_7 = true;
						last.Unknown91_0 = true;
						intersection.Unknown90_7 = true;
						intersection.Unknown91_0 = true;
					} else {
						last.Unknown90_5 = true;
						intersection.Unknown90_5 = true;
					}
				}
			}
		}
	}
}
