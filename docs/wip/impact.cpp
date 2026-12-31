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
