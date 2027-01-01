#include "ph/simulator.h"
#include <math.h>
#include "core/new.h"
#include "data/timemgr.h"
#include "mcbanger/levelsimple.h"
#include "ph/boundforcefield.h"
#include "ph/contactmgr.h"
#include "ph/impact.h"
#include "ph/sleep.h"
#include "vector/mathutil.h"

enum { MaxBrokenColliders = 10 };
static const float MaxBreakTurn = 5.0f;                  // 0x0065209C, our name

phSimulator *PHSIM;                                      // 0x006C8EEC

static int NumBrokenColliders;                           // 0x006C8EC0, what the last instance broke into
static phCollider *BrokenColliders[MaxBrokenColliders];  // 0x006C8EC4
extern phInst *BreakInsts[];                             // 0x006C9038, what an instance breaks into, for the level
extern phCollider *BreakColliders[];                     // 0x006C9060

// 0x00580A30
phSimulator::phSimulator()
{
#line 115
	ContactMgr = NEW phContactMgr;
	phContact::DisableContacts();
	NumSamples = 1;
	SampleSeconds = 0.0f;
	MaxSpeed = 2.5f;
	Unknown24 = 0;
	Collisions = 0;
}

// 0x00580A90
void phSimulator::Init(mcLevelSimple *level)
{
	Level = level;
	UsesSleep = true;
#line 141
	Unknown24 = NEW int[MaxCollisions];
	Unknown20 = 0;
	Collisions = NEW int[MaxCollisions];
	NumCollisions = 0;
}

// 0x00580AF0
void phSimulator::Reset()
{
	SampleSeconds = 0.0f;
	ContactMgr->Reset();
	NumCollisions = 0;
	Unknown20 = 0;
}

// 0x00580B20
bool phSimulator::AddCollision(int levelIndex)
{
	if (NumCollisions < MaxCollisions && Level->States[levelIndex] == phLevel::STATE_STATIC) {
		Collisions[NumCollisions] = Level->Indices[levelIndex];
		NumCollisions++;
		return true;
	}
	return false;
}

// 0x00580B60
bool phSimulator::Virtual08()
{
	Level->StartUpdate();
	NumActive = Level->NumActive;
	if (SampleSeconds > 0.0f) {
		float seconds = datTimeManager::GetSeconds();
		float invSeconds = datTimeManager::GetInvSeconds();
		int index;
		if (phContact::AreContactsEnabled()) {
			datTimeManager::SetSeconds(SampleSeconds);
			if (phContact::Unknown6C9028 > 1) {
				float oversampleSeconds = ContactMgr->GetCMSeconds();
				for (int i = phContact::Unknown6C9028 - 1; i > 0; i--) {
					for (index = Level->GetFirstActive(); index != phInst::NoLevelIndex; index = Level->GetNextActive()) {
						phCollider *collider = Level->GetActiveCollider(index);
						if (!collider->Sleep || collider->Sleep->IsAwake()) {
							phInertialCS *ics = collider->InertialCS;
							if (ics && ics->HasContacts)
								collider->FUN_00591890(oversampleSeconds);
						}
					}
					oversampleSeconds *= phContact::GetSampleRatio();
					ContactMgr->SetCMOversampleTime(oversampleSeconds);
					ContactMgr->CalcNextOverSamples();
				}
			}
		}

		if (UsesSleep) {
			for (index = Level->GetFirstActive(); index != phInst::NoLevelIndex; index = Level->GetNextActive()) {
				phSleep *sleep = Level->GetActiveCollider(index)->Sleep;
				if (sleep) {
					sleep->Update();
					if (sleep->IsReady() && !sleep->GetUnknown10())
						Level->DeactivateActive(index);
				}
			}
		}

		for (index = Level->GetFirstActive(); index != phInst::NoLevelIndex; index = Level->GetNextActive()) {
			phCollider *collider = Level->GetActiveCollider(index);
			if (!collider->Sleep || collider->Sleep->IsAwake()) {
				collider->Virtual04();
				collider->ComputeMaxMove();
				collider->ApplyGravity();
			}
		}

		if (phContact::AreContactsEnabled()) {
			ContactMgr->Update();
			datTimeManager::SetSeconds(seconds, invSeconds);
		}
		return false;
	}
	return true;
}

// 0x00580D40
void phSimulator::FUN_00580d40(phImpact *impact, int index, float share, bool useContacts)
{
	Vector3 velocityA, velocityB;
	impact->GetVelocities(index, velocityA, velocityB);
	Vector3 velocity;
	velocity.Subtract(velocityA, velocityB);
	phImpactContact &contact = impact->Contacts[index];
	Matrix34 matrixA, matrixB;
	if (impact->ColliderA)
		impact->ColliderA->GetInvMassMatrix(contact, matrixA, true);
	else
		matrixA.Zero();
	if (impact->ColliderB)
		impact->ColliderB->GetInvMassMatrix(contact, matrixB, false);
	else
		matrixB.Zero();

	float speed = velocity.Dot(contact.Normal);
	if (speed >= -0.0001f) {
		contact.Impulse.Zero();
	} else {
		Matrix34 matrix;
		matrix.Add3x3(matrixA, matrixB);
		contact.Impulse = matrix.SolveSVD(-velocity);
		impact->LimitImpulse(index, matrix, velocity, speed, share, MaxSpeed);
	}
	impact->ComputePushes(contact, matrixA, matrixB);
	contact.Impulse.Scale(share);
	contact.IsForce = false;
	if (phContact::AreContactsEnabled() && (impact->ColliderA || impact->ColliderB) && useContacts) {
		Vector3 contactVelocityA, contactVelocityB;
		impact->GetVelocities(index, contactVelocityA, contactVelocityB);
		ContactMgr->CalcImpact(impact, index, contactVelocityA, contactVelocityB);
	}
}

// 0x00581010
bool phSimulator::BreakInst(phImpact *impact, phInstBreakable *inst)
{
	phBreakResult result;
	if (inst->Break(impact, Level, result)) {
		int i, index;
		switch (result.Type) {
		case phBreakResult::SELF:
			index = Level->Indices[inst->LevelIndex];
			BrokenColliders[0] = Level->ActivateStatic(index);
			if (!BrokenColliders[0]) {
				NumBrokenColliders = 0;
				return false;
			}
			NumBrokenColliders = 1;
			break;
		case phBreakResult::LOCAL_PARTS:
			for (i = 0; i < NumBrokenColliders; i++)
				BreakInsts[i]->Matrix.Dot(inst->Matrix);
			// fall through
		case phBreakResult::PARTS:
			Level->DisableStatic(Level->Indices[inst->StartLevelIndex]);
			NumBrokenColliders = result.Count < MaxBrokenColliders ? result.Count : MaxBrokenColliders;
			for (i = 0; i < NumBrokenColliders; i++)
				BrokenColliders[i] = Level->GetCollider(Level->AddActiveObject(BreakInsts[i], false));
			break;
		case phBreakResult::COLLIDER:
			Level->DisableStatic(Level->Indices[inst->StartLevelIndex]);
			NumBrokenColliders = result.Count < MaxBrokenColliders ? result.Count : MaxBrokenColliders;
			for (i = 0; i < NumBrokenColliders; i++)
				BrokenColliders[i] = BreakColliders[i];
			break;
		case phBreakResult::GONE:
			Level->DisableStatic(Level->Indices[inst->StartLevelIndex]);
			NumBrokenColliders = 0;
			break;
		default:
			NumBrokenColliders = 0;
			return false;
		}
		if (phContact::AreContactsEnabled())
			ContactMgr->RemoveContacts(0, inst);
		return true;
	}
	NumBrokenColliders = 0;
	return false;
}

// 0x005811C0
void phSimulator::FUN_005811c0(phInst *inst, const Vector3 &impulse, const Vector3 &position)
{
	if (NumBrokenColliders > 0) {
		phArchetype *archetype = inst->GetArchetype();
		phInertialCS ics;
		ics.SetMatrix(BrokenColliders[0]->InertialCS->GetMatrix());
		ics.Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
		phCollider collider;
		collider.Init(inst, &ics, 0);
		// How the whole object would move.
		Vector3 velocity(impulse);
		velocity.Scale(archetype->GetInvMass());
		Vector3 turn(position);
		turn.Subtract(ics.Matrix.d);
		turn.Cross(impulse);
		Matrix34 transposed(inst->Matrix);
		Matrix34 scaled;
		scaled.a.Scale(transposed.a, archetype->GetInvAngInertia().x);
		scaled.b.Scale(transposed.b, archetype->GetInvAngInertia().y);
		scaled.c.Scale(transposed.c, archetype->GetInvAngInertia().z);
		transposed.Transpose();
		Matrix34 inverse;
		inverse.Dot3x3(transposed, scaled);
		inverse.Transform3x3(turn);
		for (int i = 0; i < NumBrokenColliders; i++) {
			Vector3 push(collider.InertialCS->Matrix.d);
			push.Subtract(BrokenColliders[i]->InertialCS->Matrix.d);
			push.Cross(turn);
			push.Add(velocity);
			push.Scale(BrokenColliders[i]->InertialCS->GetMass());
			BrokenColliders[i]->AddImpulse(push);
			Matrix34 inertia;
			BrokenColliders[i]->InertialCS->GetInertiaMatrix(inertia);
			inertia.Transform3x3(turn, push);
			BrokenColliders[i]->AddAngImpulse(push);
		}
	}
}

// 0x005816C0
void phSimulator::FUN_005816c0(phInst *inst, phInertialCS *inertialCS, phCollider *collider, phImpact *impact)
{
	inertialCS->SetMatrix(inst->Matrix);
	phArchetype *archetype = inst->Archetype;
	inertialCS->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
	collider->Init(inst, inertialCS, 0);
	impact->ReplaceInst(collider, inst);
	Vector3 velocity;
	inst->GetLocalVelocity(inst->Matrix.d, velocity);
	inertialCS->SetVelocity(velocity);
}

// 0x00581790
bool phSimulator::FUN_00581790(phImpact *impact)
{
	float total = 0.0f;
	int count = impact->NumContacts;
	for (int i = 0; i < count; i++) {
		phImpactContact &contact = impact->Contacts[i];
		float normal = contact.Impulse.Dot(contact.Normal);
		const Vector3 &n = contact.Normal;
		Vector3 slide(contact.Impulse.x - n.x * normal, contact.Impulse.y - n.y * normal, contact.Impulse.z - n.z * normal);
		float mag = slide.Mag2();
		mag = mag > 1e-6f ? sqrtf(mag) : 0.0f;
		total += mag - fabsf(normal) * contact.Friction;
		if (mag > 1e-12f)
			contact.PushA.AddScaled(contact.Normal, slide, contact.Friction / mag);
		else
			contact.PushA.Set(contact.Normal);
	}
	return total > 0.0f;
}

// 0x005839B0
bool phSimulator::RemoveDoubleContacts(phImpact *impact)
{
	int count = impact->NumContacts;
	bool isChanged = false;
	for (int i = 0; i < count - 1; i++) {
		for (int j = i + 1; j < count; j++) {
			if (impact->Contacts[i].PositionA.Dist2(impact->Contacts[j].PositionA) < 0.0001f
				|| impact->Contacts[i].PositionB.Dist2(impact->Contacts[j].PositionB) < 0.0001f) {
				impact->RemoveContact(j);
				count--;
				j--;
				isChanged = true;
			}
		}
	}
	return isChanged;
}

// 0x00584730
bool phSimulator::RemovePullingContacts(phImpact *impact)
{
	int count = impact->NumContacts;
	bool isUnchanged = true;
	for (int i = 0; i < count; i++) {
		const phImpactContact &contact = impact->Contacts[i];
		if (contact.Impulse.Dot(contact.Normal) < 0.0f) {
			impact->RemoveContact(i);
			count--;
			i--;
			isUnchanged = false;
		}
	}
	return isUnchanged;
}

// 0x005847A0
void phSimulator::FUN_005847a0(phImpact *impact, bool useContacts)
{
	int count = impact->NumContacts;
	if (count > 1) {
		bool calcContacts = useContacts && phContact::AreContactsEnabled() && (impact->ColliderA || impact->ColliderB);
		for (int i = 0; i < count; i++) {
			phImpactContact &contact = impact->Contacts[i];
			Vector3 velocityA, velocityB;
			impact->GetVelocities(i, velocityA, velocityB);
			Vector3 velocity;
			velocity.Subtract(velocityA, velocityB);
			impact->ScaleImpulse(contact, velocity.Dot(contact.Normal), MaxSpeed);
			if (calcContacts)
				ContactMgr->CalcImpact(impact, i, velocityA, velocityB);
			else
				contact.IsForce = false;
			Matrix34 matrixA, matrixB;
			if (impact->ColliderA)
				impact->ColliderA->GetInvMassMatrix(contact, matrixA, true);
			else
				matrixA.Zero3x3();
			if (impact->ColliderB)
				impact->ColliderB->GetInvMassMatrix(contact, matrixB, false);
			else
				matrixB.Zero3x3();
			impact->ComputePushes(contact, matrixA, matrixB);
		}
	}
}

// 0x00584970
void phSimulator::Virtual18(phImpact *impact)
{
	impact->InstB->Virtual14(impact, impact->GetInstA(-1));
	if (impact->InstA) {
		impact->GetInstA(-1)->Virtual14(impact, impact->InstB);
	} else {
		phInst *last = 0;
		for (int i = impact->NumContacts - 1; i >= 0; i--) {
			phInst *inst = impact->Contacts[i].Inst;
			if (inst != last) {
				inst->Virtual14(impact, impact->InstB);
				last = inst;
			}
		}
	}
}

// 0x00584A00
void phSimulator::Virtual04(phImpact *impact)
{
	impact->InstB->Virtual18(impact, impact->GetInstA(-1));
	if (impact->InstA) {
		impact->GetInstA(-1)->Virtual18(impact, impact->InstB);
	} else {
		phInst *last = 0;
		for (int i = impact->NumContacts - 1; i >= 0; i--) {
			phInst *inst = impact->Contacts[i].Inst;
			if (inst != last) {
				inst->Virtual18(impact, impact->InstB);
				last = inst;
			}
		}
	}
}

// 0x00584FE0
bool phSimulator::Update()
{
	bool isPaused = false;
	datTimeManager::SetTempOverSampling(true, NumSamples);
	for (int i = 0; i < NumSamples; i++) {
		isPaused = Virtual08();
		Virtual0C();
		Virtual10();
	}
	datTimeManager::SetTempOverSampling(false, NumSamples);
	Level->Virtual04();
	return isPaused;
}

// 0x00585040
phSimulator::~phSimulator()
{
	delete[] Collisions;
	delete[] Unknown24;
	delete ContactMgr;
}

// 0x00585080
bool phSimulator::TryToBreak(phInstBreakable *inst, phImpact *impact, float impulse2)
{
	float total2;
	if (impact)
		total2 = impact->GetTotalImpulse(inst).Mag2();
	else
		total2 = impulse2;
	float limit = inst->Virtual20();
	if (limit >= 0.0f && total2 > limit && BreakInst(impact, inst))
		return true;
	return false;
}

// 0x005860C0
void phSimulator::ApplyImpulse(int levelIndex, const Vector3 &impulse, const Vector3 &position, int part)
{
	phCollider *collider;
	int index;
	switch (Level->States[levelIndex]) {
	case phLevel::STATE_STATIC: {
		float impulse2 = impulse.Length2();
		index = Level->Indices[levelIndex];
		phInstBreakable *inst = (phInstBreakable *)Level->GetStaticInst(index);
		if (TryToBreak(inst, 0, impulse2)) {
			float limit = inst->Virtual20();
			Vector3 rest(impulse);
			float size = sqrtf(impulse2);
			rest.Scale((size - sqrtf(limit)) / size);
			FUN_005811c0(inst, rest, position);
		} else {
			phBound *bound = inst->Archetype->Bound;
			if (bound->IsForceField())
				((phBoundForceField *)bound)->ApplyImpulse(impulse, position, part);
		}
		return;
	}
	case phLevel::STATE_INACTIVE:
		index = Level->Indices[levelIndex];
		collider = Level->ActivateInactive(index);
		break;
	case phLevel::STATE_ACTIVE:
		collider = Level->GetCollider(levelIndex);
		break;
	default:
		return;
	}
	if (collider && collider->InertialCS)
		collider->ApplyImpulse(impulse, position, part);
}

// 0x00586220
void phSimulator::Virtual10()
{
	for (int index = Level->GetFirstActive(); index != phInst::NoLevelIndex; index = Level->GetNextActive()) {
		phCollider *collider = Level->GetActiveCollider(index);
		if (!collider->Sleep || collider->Sleep->IsAwake()) {
			collider->Virtual08();
			if (&collider->Inst->Matrix != collider->Matrix)
				collider->Inst->Matrix.Set(*collider->Matrix);
			phArchetype *archetype = collider->Inst->Archetype;
			if (archetype->IsDamped())
				ApplyDamping((phArchetypeDamp *)archetype, collider);
		}
	}
	Level->EndUpdate();
	Level->UpdateAllActive();
}

// 0x00586300
void phSimulator::FUN_00586300(phImpact *impact, bool useContacts)
{
	int count = impact->NumContacts;
	if (count > 1 && RemoveDoubleContacts(impact))
		count = impact->NumContacts;
	if (count == 1) {
		FUN_00580d40(impact, 0, 1.0f, useContacts);
	} else {
		if (count > 2) {
			FUN_00585970(impact, useContacts);
			FUN_005847a0(impact, useContacts);
		} else {
			FUN_00585120(impact, useContacts);
			FUN_005847a0(impact, useContacts);
		}
	}
}

// An instance broke: its pieces get what is left of the impulse.
// 0x00586370
void phSimulator::FUN_00586370(phInst *inst, phImpact *impact)
{
	float total2 = impact->GetTotalImpulse(inst).Mag2();
	int count = impact->NumContacts;
	float scale = 0.0f;
	if (!impact->HasImpulses && total2 > 1e-6f) {
		// The part of the impulse that it took to break it.
		scale = ((phInstBreakable *)inst)->Virtual20() / total2;
		for (int i = 0; i < count; i++) {
			phImpactContact &contact = impact->Contacts[i];
			contact.Impulse.Scale(scale);
			contact.PushA.Zero();
			contact.PushB.Zero();
		}
		impact->ApplyImpulses();
	}
	if (NumBrokenColliders > 0) {
		phArchetype *archetype = inst->GetArchetype();
		phInertialCS ics;
		ics.Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
		phCollider collider;
		collider.Init(inst, &ics, 0);
		impact->ReplaceInst(&collider, inst);
		if (scale > 0.999999f)
			scale = 0.0f;
		else if (scale < 1e-6f)
			scale = 1.0f;
		else
			scale = sqrtf(1.0f - scale);
		if (!impact->HasImpulses) {
			collider.TakeInstVelocity();
			FUN_00586300(impact, false);
			count = impact->NumContacts;
			for (int i = 0; i < count; i++)
				impact->Contacts[i].Impulse.Scale(scale);
		}
		// How the whole object would move.
		Vector3 velocity(impact->GetTotalImpulse(collider.Inst));
		velocity.Scale(archetype->GetInvMass());
		velocity.Clamp(-100.0f, 100.0f);
		Vector3 turn;
		impact->GetTurn(turn, &collider);
		Matrix34 inverse;
		ics.GetInverseInertiaMatrix(inverse);
		inverse.Transform3x3(turn);
		turn.Clamp(-MaxBreakTurn, MaxBreakTurn);
		impact->ReplaceCollider(&collider, inst);
		Vector3 push;
		if (inst == impact->GetInstA(-1))
			impact->GetPushA(push);
		else
			impact->GetPushB(push);
		for (int i = 0; i < NumBrokenColliders; i++) {
			Vector3 impulse(collider.InertialCS->Matrix.d);
			phCollider *broken = BrokenColliders[i];
			impulse.Subtract(broken->InertialCS->Matrix.d);
			impulse.Cross(turn);
			impulse.Add(velocity);
			impulse.Scale(broken->InertialCS->GetMass());
			broken->AddImpulse(impulse);
			Matrix34 inertia;
			broken->InertialCS->GetInertiaMatrix(inertia);
			inertia.Transform3x3(turn, impulse);
			broken->AddAngImpulse(impulse);
			if (broken->InertialCS)
				broken->InertialCS->Push(push, ORIGIN, 0);
		}
	}
}

// 0x005869B0
void phSimulator::Virtual14(phImpact *impact)
{
	impact->SetMaterials();
	if (!impact->HasImpulses) {
		for (int i = 0; i < impact->NumContacts; i++)
			impact->Contacts[i].IsForce = false;
		Virtual18(impact);
		FUN_00586300(impact, true);
	}
	if (impact->NumContacts > 0) {
		Virtual04(impact);
		impact->ApplyImpulses();
	}
}

// 0x00586C00
void phSimulator::FUN_00586c00(phImpact *impact)
{
	impact->SetMaterials();
	if (!impact->HasImpulses) {
		for (int i = 0; i < impact->NumContacts; i++)
			impact->Contacts[i].IsForce = false;
		Virtual18(impact);
		FUN_00586a10(impact);
		if (impact->NumContacts > 0) {
			Virtual04(impact);
			impact->ApplyImpulses();
		}
	} else if (impact->NumContacts > 0) {
		Virtual04(impact);
		if (impact->ColliderA || impact->ColliderB) {
			impact->ApplyImpulses();
		} else {
			phInst *inst = 0;
			if (impact->BoundA->IsForceField() && Level->States[impact->InstB->LevelIndex] == phLevel::STATE_STATIC)
				inst = impact->InstB;
			else if (impact->BoundB->IsForceField() && Level->States[impact->GetInstA(-1)->LevelIndex] == phLevel::STATE_STATIC)
				inst = impact->GetInstA(-1);
			if (inst && TryToBreak((phInstBreakable *)inst, impact, 0.0f))
				FUN_00586370(inst, impact);
		}
	}
}

// 0x00586D00
void phSimulator::FUN_00586d00(phImpact *impact)
{
	for (int i = Unknown20 - 1; i >= 0; i--) {
		int index = Unknown24[i];
		if (!Level->IsNotStatic(index)) {
			phInst *inst = Level->GetStaticInst(index);
			phBound *bound = inst->Archetype->Bound;
			Vector3 center(inst->Matrix.d);
			float radius = bound->GetOverhang();
			int types = inst->Archetype->IncludeFlags & ~9;
			if (Level->CullSphere(center, radius, types)) {
				bool isGone = false;
				int j;
				for (j = Level->NumCulledActive - 1; j >= 0 && !isGone; j--) {
					phCollider *collider = Level->GetCulledCollider(j);
					if (collider->Sleep && (collider->Sleep->IsAsleep() || collider->Sleep->IsReady())) {
						impact->Init(collider, inst, bound);
						impact->Unknown08 = true;
						if (impact->FindContacts()) {
							FUN_00586c00(impact);
							if (Level->IsNotStatic(index))
								isGone = true;
						}
					}
				}
				for (j = Level->NumCulledInactive - 1; j >= 0 && !isGone; j--) {
					phInst *other = Level->GetCulledInactiveInst(j);
					impact->Init(inst, bound, other, other->Archetype->Bound);
					if (impact->FindContacts()) {
						int otherIndex = Level->GetCulledInactive(j);
						phCollider *collider = Level->ActivateInactive(otherIndex);
						impact->ReplaceInst(collider, other);
						FUN_00586c00(impact);
						if (Level->IsNotStatic(index))
							isGone = true;
					} else {
						Level->GetCulledInactive(j);
					}
				}
			}
		}
	}
	Unknown20 = 0;
}

// 0x00586EB0
void phSimulator::FUN_00586eb0(phImpact *impact)
{
	for (int i = NumCollisions - 1; i >= 0; i--) {
		int index = Collisions[i];
		if (!Level->IsNotStatic(index)) {
			phInst *inst = Level->GetStaticInst(index);
			phBound *bound = inst->Archetype->Bound;
			Vector3 center(inst->Matrix.d);
			float radius = bound->GetOverhang();
			int types = inst->Archetype->IncludeFlags;
			if (Level->CullSphere(center, radius, types)) {
				bool isGone = false;
				int j;
				for (j = Level->NumCulledActive - 1; j >= 0 && !isGone; j--) {
					phCollider *collider = Level->GetCulledCollider(j);
					if (collider->Sleep && (collider->Sleep->IsAsleep() || collider->Sleep->IsReady())) {
						impact->Init(collider, inst, bound);
						impact->Unknown08 = true;
						if (impact->FindContacts()) {
							FUN_00586c00(impact);
							if (Level->IsNotStatic(index))
								isGone = true;
						}
					}
				}
				for (j = Level->NumCulledInactive - 1; j >= 0 && !isGone; j--) {
					phInst *other = Level->GetCulledInactiveInst(j);
					impact->Init(inst, bound, other, other->Archetype->Bound);
					if (impact->FindContacts()) {
						int otherIndex = Level->GetCulledInactive(j);
						phCollider *collider = Level->ActivateInactive(otherIndex);
						impact->ReplaceInst(collider, other);
						FUN_00586c00(impact);
						if (Level->IsNotStatic(index))
							isGone = true;
					} else {
						Level->GetCulledInactive(j);
					}
				}
				for (j = Level->NumCulledStatic - 1; j >= 0 && !isGone; j--) {
					phInst *other = Level->GetCulledStaticInst(j);
					bool isNew = other != inst;
					if (isNew) {
						// Those that come later in the list test this one.
						for (int k = i - 1; k >= 0; k--) {
							if (Level->GetStaticInst(Collisions[k]) == other)
								isNew = false;
						}
					}
					if (isNew) {
						impact->Init(inst, bound, other, other->Archetype->Bound);
						if (impact->FindContacts()) {
							FUN_00586c00(impact);
							if (Level->IsNotStatic(index))
								isGone = true;
						}
					}
				}
				// All fixed objects together are one impact.
				impact->Reset();
				impact->SetInstB(inst, bound);
				for (j = Level->NumCulledFixed - 1; j >= 0 && !isGone && !impact->IsFull(); j--) {
					phInst *other = Level->GetCulledFixedInst(j);
					impact->SetInstA(other, other->Archetype->Bound);
					bool isFlipped = impact->SortBounds();
					int first = impact->NumOldContacts;
					impact->FindContacts();
					if (isFlipped)
						impact->Flip(first);
					impact->SetContactInsts();
					impact->StartContacts();
				}
				if (impact->NumContacts > 0) {
					impact->FUN_005c3560();
					FUN_00586c00(impact);
				}
			}
		}
	}
	NumCollisions = 0;
}
