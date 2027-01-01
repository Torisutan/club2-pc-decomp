// Not exact yet, from src/age/ph/boundcomposite.cpp.
#include "ph/bound.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/materialmgr.h"
#include "ph/mathinertia.h"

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
