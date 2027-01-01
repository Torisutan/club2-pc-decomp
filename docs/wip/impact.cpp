// phImpact::GetTurn: only the addition to sum.y differs (retail fadd [sum.y], we get fld [sum.y] and fadd st(1)).
#include "ph/impact.h"

// 9 variants. Differs in which of the first two rows of the second transform is written first, and in which share of the push stays on
// the x87 stack.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 8: Length2() for both leaves 15 lines.
// Round 9: 4 variants: none below 15 lines.
// 0x00592730
void phImpact::ComputePushes(phImpactContact &contact, const Matrix34 &matrixA, const Matrix34 &matrixB) const
{
	float depth = contact.Depth - Tolerance;
	if (depth <= 0.0f) {
		contact.PushA.Zero();
		contact.PushB.Zero();
		return;
	}
	Vector3 moveA(contact.Normal);
	moveA.Dot3x3(matrixA);
	float moveA2 = moveA.Length2();
	Vector3 moveB(contact.Normal);
	moveB.Dot3x3(matrixB);
	float moveB2 = moveB.Mag2();
	float shareA, shareB;
	if (moveA2 > moveB2) {
		shareA = 1.0f / (sqrtf(moveB2 / moveA2) + 1.0f);
		shareB = 1.0f - shareA;
	} else if (moveB2 > moveA2) {
		shareB = 1.0f / (sqrtf(moveA2 / moveB2) + 1.0f);
		shareA = 1.0f - shareB;
	} else {
		shareA = 0.5f;
		shareB = 0.5f;
	}
	contact.PushA.Scale(contact.Normal, shareA * depth);
	contact.PushB.Scale(contact.Normal, -(shareB * depth));
	// Nothing is pushed down if the other one can go up.
	bool isLimitedA = ColliderA && ColliderA->Inst && ColliderA->Inst->Archetype && (ColliderA->Inst->Archetype->TypeFlags & 0x40);
	bool isLimitedB = ColliderB && ColliderB->Inst && ColliderB->Inst->Archetype && (ColliderB->Inst->Archetype->TypeFlags & 0x40);
	if (contact.PushA.y < 0.0f && moveB2 > 0.0f) {
		if (isLimitedB)
			contact.PushB.y += Min(-contact.PushA.y, contact.PushB.y);
		else
			contact.PushB.y -= contact.PushA.y;
		contact.PushA.y = 0.0f;
	} else if (contact.PushB.y < 0.0f && moveA2 > 0.0f) {
		if (isLimitedA)
			contact.PushA.y += Min(-contact.PushB.y, contact.PushA.y);
		else
			contact.PushA.y -= contact.PushB.y;
		contact.PushB.y = 0.0f;
	}
}
