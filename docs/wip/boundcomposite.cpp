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

// 8 variants. Differs only in the operand order of one product (min.y * m.b.z), twice.
// 0x005A5E40
void phBoundComposite::FUN_005a5e40()
{
	Min.Set(FLT_MAX, FLT_MAX, FLT_MAX);
	Max.Set(-FLT_MAX, -FLT_MAX, -FLT_MAX);
	for (int i = NumBounds - 1; i >= 0; i--) {
		if (Bounds[i]) {
			const Matrix34 &m = Matrices[i];
			const Vector3 &min = Bounds[i]->Min;
			const Vector3 &max = Bounds[i]->Max;
			Min.x = ::Min(Min.x, ::Min(min.x * m.a.x, max.x * m.a.x) + ::Min(min.y * m.b.x, max.y * m.b.x)
				+ ::Min(min.z * m.c.x, max.z * m.c.x) + m.d.x);
			Min.y = ::Min(Min.y, ::Min(min.x * m.a.y, max.x * m.a.y) + ::Min(min.y * m.b.y, max.y * m.b.y)
				+ ::Min(min.z * m.c.y, max.z * m.c.y) + m.d.y);
			Min.z = ::Min(Min.z, ::Min(min.x * m.a.z, max.x * m.a.z) + ::Min(min.y * m.b.z, max.y * m.b.z)
				+ ::Min(min.z * m.c.z, max.z * m.c.z) + m.d.z);
			Max.x = ::Max(Max.x, ::Max(min.x * m.a.x, max.x * m.a.x) + ::Max(min.y * m.b.x, max.y * m.b.x)
				+ ::Max(min.z * m.c.x, max.z * m.c.x) + m.d.x);
			Max.y = ::Max(Max.y, ::Max(min.x * m.a.y, max.x * m.a.y) + ::Max(min.y * m.b.y, max.y * m.b.y)
				+ ::Max(min.z * m.c.y, max.z * m.c.y) + m.d.y);
			Max.z = ::Max(Max.z, ::Max(min.x * m.a.z, max.x * m.a.z) + ::Max(min.y * m.b.z, max.y * m.b.z)
				+ ::Max(min.z * m.c.z, max.z * m.c.z) + m.d.z);
		}
	}
	Offset.Average(Min, Max);
	IsOffset = Offset.IsNonZero();
	Unknown3C = sqrtf(::Max(Max.Mag2(), Min.Mag2()));
	UpdateTolerance();
}

// 6 variants. Differs only in the order of the terms of two rows of the two Transform3x3 calls.
// 0x005A6F80
bool phBoundComposite::TestImpact(phImpact *impact)
{
	const phBound *boundB = impact->BoundB;
	const Matrix34 *matrixA = impact->MatrixA;
	Matrix34 lastMatrixA(impact->LastMatrixA);
	int numOldContacts = impact->NumOldContacts;
	bool isHit = false;
	for (int i = NumBounds - 1; i >= 0; i--) {
		phBound *bound = Bounds[i];
		if (bound) {
			Matrix34 matrix(Matrices[i]);
			matrix.Dot(*matrixA);
			Vector3 center(matrix.d);
			if (bound->IsOffset) {
				Vector3 offset;
				matrix.Transform3x3(bound->Offset, offset);
				center.Add(offset);
			}
			center.Subtract(impact->MatrixB->d);
			if (boundB->IsOffset) {
				Vector3 offset;
				impact->MatrixB->Transform3x3(boundB->Offset, offset);
				center.Subtract(offset);
			}
			float radius = bound->Radius + boundB->Radius;
			if (center.Mag2() < radius * radius) {
				impact->SetBoundA(bound);
				impact->MatrixA = &matrix;
				impact->LastMatrixA.Dot(LastMatrices[i], lastMatrixA);
				bool isFlipped = impact->SortBounds();
				int first = impact->NumOldContacts;
				if (impact->BoundA->TestImpact(impact)) {
					isHit = true;
					if (isFlipped)
						impact->Flip(first);
					for (int j = impact->NumContacts - 1; j >= first; j--)
						impact->Contacts[j].PartA = i;
					if (impact->IsFull())
						i = -1;
					impact->StartContacts();
				} else if (isFlipped) {
					impact->Flip(first);
				}
			}
		}
	}
	impact->SetBoundA(this);
	impact->MatrixA = matrixA;
	impact->LastMatrixA.Set(lastMatrixA);
	impact->NumOldContacts = numOldContacts;
	return isHit;
}

// Over the limit of 10 compiles: 10 versions of this function, 1 more in a copy of the tree with another matrix34.h, and about 530 compiles of
// small test functions on the order of x87 sums (build/phbig/syn*.py), which also count as probes. Do not spend more on it.
// Differs only in the order of the terms of the second UnTransform (EndPos): retail adds y, z, x in all three rows, ours z, y, x; and in one
// filler instruction.
// 0x005A77F0
int phBoundComposite::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	float inDistance = 2.0f;
	float outDistance = -1.0f;
	if (WholeBound)
		return WholeBound->FindIntersections(segment, in, out);
	bool isAny = !in || segment->Flag == 3;
	int numIn = 0;
	int numOut = 0;
	int bestIn = 0;
	int bestOut = 0;
	for (int i = 0; i < NumBounds; i++) {
		if (Bounds[i]) {
			phSegment local;
			phIntersection hits[2];
			const Matrix34 &matrix = Matrices[i];
			matrix.UnTransform(segment->StartPos, local.StartPos);
			matrix.UnTransform(segment->EndPos, local.EndPos);
			int count = Bounds[i]->FindIntersections(&local, &hits[0], &hits[1]);
			if (count && isAny)
				return 1;
			for (int j = 0; j < count; j++) {
				if (hits[j].Distance <= inDistance && (hits[j].IsFront || hits[j].Distance < inDistance)) {
					*in = hits[j];
					in->Part = i;
					inDistance = hits[j].Distance;
					numIn = 1;
					ActiveBound = i;
					bestIn = i;
				}
				// The original sets inDistance here too, so that the last one counts as the way out.
				if (out && hits[j].Distance >= outDistance && (!hits[j].IsFront || hits[j].Distance > outDistance)) {
					*out = hits[j];
					out->Part = i;
					inDistance = hits[j].Distance;
					numOut = 1;
					ActiveBound = i;
					bestOut = i;
				}
			}
		}
	}
	if (numIn)
		in->Transform(Matrices[bestIn]);
	if (numOut)
		out->Transform(Matrices[bestOut]);
	return numIn + numOut;
}
