// phJoint::Init: only the order of the products for y and z differs (retail adds the b and c rows first, then a).
// phJoint::ComputeJointPush: about 40 lines differ: retail keeps the share in a register between the products and negates the gap
// in one temporary. Both objects get the same share, so the push is only right for equal masses.
#include "ph/joint.h"

// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 9: 7 variants: none below 12 lines.
// 0x00599A10
void phJoint::Init(phJointedInertialCS *ics1, phJointedInertialCS *ics2, const Vector3 &offset1, const Vector3 &offset2)
{
	ICS1 = ics1;
	ICS2 = ics2;
	ICS1->Joint = this;
	ICS2->Joint = this;
	Offset1.Set(offset1);
	Offset2.Set(offset2);
	ICS1->GetMatrix().Transform(Offset1, PremultipliedOffset1);
	Reset();
}

// 0x00599820
void phJoint::ComputeJointPush()
{
	Vector3 gap;
	gap.Dot(Offset2, ICS2->GetMatrix());
	gap.Subtract(PremultipliedOffset);
	if (gap.IsNonZero()) {
		float mass = ICS1->GetMass();
		float share = mass * (1.0f / (ICS2->GetMass() + mass));
		Vector3 push;
		push.Scale(gap, share);
		ICS1->Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
		push.Scale(-gap, share);
		ICS2->Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
	}
}

// Differs in the order of the products of the y and z rows of the transform. 10 variants.
// 0x00599A10
void phJoint::Init(phJointedInertialCS *ics1, phJointedInertialCS *ics2, const Vector3 &offset1, const Vector3 &offset2)
{
	ICS1 = ics1;
	ICS2 = ics2;
	ICS1->Joint = this;
	ICS2->Joint = this;
	Offset1.Set(offset1);
	Offset2.Set(offset2);
	PremultipliedOffset1.Dot(Offset1, ICS1->Matrix);
	Reset();
}
