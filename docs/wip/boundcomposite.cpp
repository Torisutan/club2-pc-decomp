// Not exact yet, from src/age/ph/boundcomposite.cpp.
#include "ph/bound.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/materialmgr.h"
#include "ph/mathinertia.h"

// Order of the terms of the two matrix products (9 variants).
// Round 11: segment->UnTransform(Matrices[i], local) leaves 8 lines, only the first row of EndPos (retail y, z, x). With a method that takes
// both ends and the matrix 6.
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
// Round 11 (5 variants): functions for the offset or the centre of a bound: 318 lines; Dot3x3 the same 18; the offset turned in place 244.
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

