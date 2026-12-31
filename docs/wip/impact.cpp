// phImpact::GetTurn: only the addition to sum.y differs (retail fadd [sum.y], we get fld [sum.y] and fadd st(1)).
#include "ph/impact.h"

// 0x00592B50
void phImpact::GetTurn(Vector3 &turn, const phCollider *collider) const
{
	const phInst *inst = collider->Inst;
	Vector3 sum;
	sum.Set(ORIGIN);
	bool isA = collider == ColliderA;
	for (int i = 0; i < NumContacts; i++) {
		Vector3 offset;
		if (isA)
			offset.Subtract(Contacts[i].PositionA, ColliderA->InertialCS->Matrix.d);
		else
			offset.Subtract(Contacts[i].PositionB, ColliderB->InertialCS->Matrix.d);
		Vector3 impulse;
		GetImpulse(i, inst, impulse);
		offset.Cross(impulse);
		sum.Add(sum, offset);
	}
	turn.Set(sum);
}

// 9 variants. Differs in which of the first two rows of the second transform is written first, and in which share of the push stays on
// the x87 stack.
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
	float moveA2 = moveA.Mag2();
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

// 6 variants. Differs only in the operand order of one product (velocity.x * Normal.x) in the second dot product.
// 0x00592ED0
void phImpact::LimitImpulse(int index, const Matrix34 &matrix, const Vector3 &velocity, float speed, float share, float maxSpeed)
{
	phImpactContact &contact = Contacts[index];
	float normalImpulse = contact.Impulse.Dot(contact.Normal);
	Vector3 normalPart(contact.Normal);
	normalPart.Scale(normalImpulse);
	Vector3 tangent(contact.Impulse);
	tangent.Subtract(normalPart);
	float tangent2 = tangent.Mag2();
	float limit = normalImpulse * contact.Friction;
	if (tangent2 > limit * limit) {
		Vector3 direction(contact.Normal), result;
		direction.AddScaled(tangent, contact.Friction / sqrtf(tangent2));
		matrix.Transform3x3(direction, result);
		float change = result.Dot(contact.Normal);
		if (fabsf(change) >= 1e-5f)
			contact.Impulse.Scale(direction, -(velocity.Dot(contact.Normal) / change * share));
		else
			contact.Impulse.Zero();
	}
	ScaleImpulse(contact, speed, maxSpeed);
}
