// Not exact yet, from src/age/ph/boundcomposite.cpp.
#include "ph/boundcomposite.h"

// Order of the terms in the length (5 variants).
// 0x005A6270
float phBoundComposite::ComputeRadius(const Matrix34 *matrices) const
{
	float radius = 0.0f;
	for (int i = NumBounds - 1; i >= 0; i--) {
		if (Bounds[i])
			radius = ::Max(radius, Bounds[i]->GetWorldOffset(matrices[i]).Mag() + Bounds[i]->Radius);
	}
	return radius;
}

// Order of the terms of the last rotation (4 variants).
// 0x005A6580
bool phBoundComposite::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	if (WholeBound)
		return WholeBound->TestPoint(point, intersection);
	int best = -1;
	Vector3 normal(ORIGIN);
	float depth = FLT_MAX;
	int index = 0;
	int part = 0;
	for (int i = 0; i < NumBounds; i++) {
		if (Bounds[i]) {
			Vector3 local;
			Matrices[i].UnTransform(point, local);
			if (Bounds[i]->TestPoint(local, intersection) && intersection->Depth < depth) {
				depth = intersection->Depth;
				normal.Set(intersection->Normal);
				best = i;
				index = intersection->Index;
				part = i;
			}
		}
	}
	if (best >= 0) {
		normal.Dot3x3(Matrices[best]);
		intersection->Set(point, normal, 0.0f, depth, index, false, part);
		return true;
	}
	return false;
}

// Order of the terms of the two matrix products (9 variants).
// 0x005A6770
bool phBoundComposite::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	int best = 0;
	bool hit = false;
	if (WholeBound)
		return WholeBound->TestSegment(segment, intersection, maxDistance);
	bool isAny = !intersection || segment->Flag == 2;
	intersection->Distance = maxDistance;
	phSegment local;
	local.Flag = segment->Flag;
	for (int i = 0; i < NumBounds; i++) {
		if (Bounds[i]) {
			Matrices[i].UnTransform(segment->StartPos, local.StartPos);
			Matrices[i].UnTransform(segment->EndPos, local.EndPos);
			if (Bounds[i]->TestSegment(&local, intersection, intersection->Distance)) {
				if (isAny)
					return true;
				intersection->Part = i;
				best = i;
				hit = true;
				ActiveBound = i;
			}
		}
	}
	if (hit)
		intersection->Transform(Matrices[best]);
	return hit;
}
