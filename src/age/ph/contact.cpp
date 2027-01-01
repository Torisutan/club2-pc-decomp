#include "ph/contact.h"
#include "ph/swap.h"
#include "ph/tolerance.h"
#include <math.h>

bool phContact::ContactsEnabledFlag;
int phContact::Unknown6C9028;
float phContact::LastSeconds;
float phContact::SampleRatio = 1.0f;
float phContact::InvSamples = 1.0f;
int phContact::NumSamples = 1;
float phContact::DampingScale;
float phContact::SpringMove;
float phContact::SpringScale;

// What an instance breaks into, for the level. The simulator and the breakable objects use them. Our names.
phInst *BreakInsts[10];                                  // 0x006C9038
phCollider *BreakColliders[10];                          // 0x006C9060

// 0x0058FE60
void phInertialCS::ApplyContactForce(const Vector3 &force, const Vector3 &position)
{
	ContactForce.Add(force);
	Vector3 torque;
	torque.Subtract(position, Matrix.d);
	torque.Cross(force);
	ContactTorque.Add(torque);
}

// 0x0058FF00
void phContact::SetSamples(int samples)
{
	NumSamples = samples;
	SampleRatio = 1.0f;
	if (samples > 0)
		InvSamples = 1.0f / samples;
}

// 0x0058FF30
void phContact::ComputeInvSamples()
{
	if (NumSamples > 1)
		InvSamples = (SampleRatio - 1.0f) / (powf(SampleRatio, NumSamples) - 1.0f);
}

// 0x0058FF70
void phContact::DisableContacts()
{
	ContactsEnabledFlag = false;
	SetBoundTolerance(0.0f);
}

// 0x0058FF80
void phContact::Copy(const phContact &contact)
{
	Type = contact.Type;
	IndexA = contact.IndexA;
	IndexB = contact.IndexB;
	PartA = contact.PartA;
	PartB = contact.PartB;
	InstA = contact.InstA;
	InstB = contact.InstB;
	Position = contact.Position;
	Normal = contact.Normal;
	Friction = contact.Friction;
	Elasticity = contact.Elasticity;
	A.Set(contact.A);
	B.Set(contact.B);
	State = contact.State;
	LastState = contact.LastState;
	Unknown58 = contact.Unknown58;
	Unknown5C = contact.Unknown5C;
	Spring = contact.Spring;
	Damping = contact.Damping;
	Unknown54 = contact.Unknown54;
	Unknown70 = contact.Unknown70;
	Unknown6C = contact.Unknown6C;
	Unknown68 = contact.Unknown68;
	Unknown74 = contact.Unknown74;
	Unknown80 = contact.Unknown80;
	Unknown8C = contact.Unknown8C;
}

// The spring force of the contact. None if it would pull.
// 0x005900A0
Vector3 phContact::GetForce(const Vector3 *extra) const
{
	Vector3 move;
	move.Scale(Normal, Unknown58);
	move.Add(Unknown5C);
	if (extra)
		move.Subtract(*extra);
	move.Scale(Spring);
	if (-move.DotProduct(Normal) <= Spring * ((Unknown58 + 1.0f) * 0.0001f))
		return move;
	return ORIGIN;
}

// 0x00590190
const phInst *phContactObject::GetInst() const
{
	return Collider ? Collider->Inst : Inst;
}

// 0x005901A0
phInertialCS *phContactObject::GetInertialCS() const
{
	return Collider ? Collider->InertialCS : 0;
}

// 0x005901B0
void phContactObject::GetLocalVelocity(const phContact &contact, Vector3 &velocity) const
{
	if (Collider && Collider->InertialCS)
		Collider->InertialCS->GetLocalVelocity(contact.Position, velocity, 0);
	else
		velocity.Zero();
}

// 0x005901F0
void phContactObject::ApplyForce(const Vector3 &force, const phContact &contact, const Matrix34 &gradient) const
{
	if (Collider)
		Collider->ApplyContactForce(force, contact.Position, &gradient, 0, 0, 0);
}

// 0x00590220
const Matrix34 &phContactObject::GetMatrix() const
{
	return Collider ? Collider->InertialCS->Matrix : Inst->Matrix;
}

// 0x00590240
phBound *phContactObject::GetBound() const
{
	return Collider ? Collider->Bound : Inst->Archetype->Bound;
}

// 0x00590260
const phInst *GetInstA(const phImpact &impact)
{
	return impact.ColliderA ? impact.ColliderA->Inst : impact.GetInstA(-1);
}

// 0x00590280
const phInst *GetInstB(const phImpact &impact)
{
	return impact.ColliderB ? impact.ColliderB->Inst : impact.InstB;
}

// 0x00590340
void phContact::SetSamples(int samples, float ratio)
{
	if (ratio <= 1.0f) {
		SetSamples(samples);
	} else {
		NumSamples = samples;
		SampleRatio = ratio;
		ComputeInvSamples();
	}
}

// 0x00590380
void phContact::Init(const phImpact &impact, int index)
{
	const phImpactContact &contact = impact.Contacts[index];
	Type = contact.Type;
	IndexA = contact.IndexA;
	IndexB = contact.IndexB;
	PartA = contact.PartA;
	PartB = contact.PartB;
	Position = contact.PositionA;
	Normal = contact.Normal;
	Friction = contact.Friction;
	Elasticity = contact.Elasticity;
	Unknown54 = false;
	A.Set(impact.ColliderA, impact.GetInstA(-1));
	B.Set(impact.ColliderB, impact.InstB);
	InstA = A.GetInst();
	InstB = B.GetInst();
	State = NONE;
	LastState = NONE;
	Unknown58 = 0.0f;
	Unknown5C.Zero();
	Unknown70 = 0.0f;
	Unknown6C = 0.0f;
	Unknown68 = 0.0f;
	Unknown8C = 0.0f;
	Unknown74.Zero();
	Unknown80.Zero();
	float mass = impact.GetMass();
	Spring = SpringScale / SpringMove * mass * 0.25f;
	Damping = DampingScale * mass * 0.5f;
}

// 0x005904D0
bool phContact::IsSame(const phImpact &impact, int index) const
{
	const phImpactContact &contact = impact.Contacts[index];
	return (contact.Type == Type && contact.IndexA == IndexA && contact.IndexB == IndexB && GetInstA(impact) == InstA
		&& GetInstB(impact) == InstB && contact.PartA == PartA && contact.PartB == PartB)
		|| (contact.Type == (3 - Type) % 3 && contact.IndexA == IndexB && contact.IndexB == IndexA && GetInstA(impact) == InstB
		&& GetInstB(impact) == InstA && contact.PartA == PartB && contact.PartB == PartA);
}

// 0x005905A0
void phContact::Flip()
{
	Type = (3 - Type) % 3;
	Swap(IndexA, IndexB);
	Swap(PartA, PartB);
	Swap(InstA, InstB);
	Normal.Negate();
	Swap(A, B);
	Swap(Unknown74, Unknown80);
	Unknown5C.Negate();
}
