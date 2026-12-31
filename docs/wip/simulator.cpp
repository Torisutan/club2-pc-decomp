// Not exact yet, from src/age/ph/simulator.cpp.
#include "ph/simulator.h"

// 14 variants. Differs in the operand order of one product (Impulse.y * Normal.y) in the dot product.
// 0x00581790
bool phSimulator::FUN_00581790(phImpact *impact)
{
	float total = 0.0f;
	int count = impact->NumContacts;
	for (int i = 0; i < count; i++) {
		phImpactContact &contact = impact->Contacts[i];
		const Vector3 &n = contact.Normal;
		float normal = contact.Impulse.Dot(n);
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

// 13 variants. Differs in the operand order of two products (row b and row c times Velocity.x).
// 0x00584A90
void phSimulator::ApplyDamping(phArchetypeDamp *archetype, phCollider *collider)
{
	phInertialCS *ics = collider->InertialCS;
	Vector3 velocity, temp;
	const Matrix34 *matrix = &ics->Matrix;
	const Vector3 &v = ics->Velocity;
	velocity.Set(v.Dot(matrix->a), matrix->b.Dot(v), matrix->c.Dot(v));
	Vector3 damping(0.0f, 0.0f, 0.0f);
	if (archetype->IsDampingOn(phArchetypeDamp::LINEAR_V2)) {
		damping.Abs(velocity);
		damping.Multiply(velocity);
		damping.Multiply(archetype->Damping[phArchetypeDamp::LINEAR_V2]);
	}
	if (archetype->IsDampingOn(phArchetypeDamp::LINEAR_V)) {
		temp.Set(velocity);
		temp.Multiply(archetype->Damping[phArchetypeDamp::LINEAR_V]);
		damping.Add(temp);
	}
	if (archetype->IsDampingOn(phArchetypeDamp::LINEAR_C)) {
		temp.Set(archetype->Damping[phArchetypeDamp::LINEAR_C]);
		damping.x += velocity.x > 0.0f ? temp.x : -temp.x;
		damping.y += velocity.y > 0.0f ? temp.y : -temp.y;
		damping.z += velocity.z > 0.0f ? temp.z : -temp.z;
	}
	float seconds = datTimeManager::GetSeconds();
	float invSeconds = datTimeManager::GetInvSeconds();
	if (fabsf(damping.x) * seconds > fabsf(velocity.x))
		damping.x = velocity.x * invSeconds;
	if (fabsf(damping.y) * seconds > fabsf(velocity.y))
		damping.y = velocity.y * invSeconds;
	if (fabsf(damping.z) * seconds > fabsf(velocity.z))
		damping.z = velocity.z * invSeconds;
	damping.Scale(-ics->Mass);
	ics->Matrix.Transform3x3(damping, temp);
	collider->AddForce(temp);

	ics = collider->InertialCS;
	matrix = &ics->Matrix;
	const Vector3 &w = ics->AngVelocity;
	velocity.Set(w.Dot(matrix->a), matrix->b.Dot(w), matrix->c.Dot(w));
	damping.Zero();
	if (archetype->IsDampingOn(phArchetypeDamp::ANGULAR_V2)) {
		damping.Abs(velocity);
		damping.Multiply(velocity);
		damping.Multiply(archetype->Damping[phArchetypeDamp::ANGULAR_V2]);
	}
	if (archetype->IsDampingOn(phArchetypeDamp::ANGULAR_V)) {
		temp.Set(velocity);
		temp.Multiply(archetype->Damping[phArchetypeDamp::ANGULAR_V]);
		damping.Add(temp);
	}
	if (archetype->IsDampingOn(phArchetypeDamp::ANGULAR_C)) {
		temp.Set(archetype->Damping[phArchetypeDamp::ANGULAR_C]);
		damping.x += velocity.x > 0.0f ? temp.x : -temp.x;
		damping.y += velocity.y > 0.0f ? temp.y : -temp.y;
		damping.z += velocity.z > 0.0f ? temp.z : -temp.z;
	}
	if (fabsf(damping.x) * seconds > fabsf(velocity.x))
		damping.x = velocity.x * invSeconds;
	if (fabsf(damping.y) * seconds > fabsf(velocity.y))
		damping.y = velocity.y * invSeconds;
	if (fabsf(damping.z) * seconds > fabsf(velocity.z))
		damping.z = velocity.z * invSeconds;
	damping.Multiply(ics->AngInertia);
	ics->Matrix.Transform3x3(Vector3(-damping.x, -damping.y, -damping.z), temp);
	collider->AddTorque(temp);
}

// 12 variants. Differs in one place: retail sets ecx for the last call one instruction earlier.
// 0x00585EB0
bool phSimulator::ApplyForce(int levelIndex, Vector3 &force, const Vector3 &position, float mass)
{
	phCollider *collider;
	int index;
	switch (Level->States[levelIndex]) {
	case phLevel::STATE_STATIC: {
		float seconds = datTimeManager::GetSeconds();
		float impulse = force.Mag2() * seconds * seconds;
		index = Level->Indices[levelIndex];
		phInstBreakable *inst = (phInstBreakable *)Level->GetStaticInst(index);
		if (!TryToBreak(inst, 0, impulse))
			return false;
		Vector3 whole(force);
		whole.Scale(seconds);
		impulse = sqrtf(impulse);
		Vector3 rest;
		rest.Scale(whole, (impulse - sqrtf(inst->Virtual20())) / impulse);
		force.SubtractScaled(rest, datTimeManager::GetInvSeconds());
		float instMass = inst->Archetype->GetMass();
		rest.Scale(instMass / (instMass + mass));
		FUN_005811c0(inst, rest, position);
		force.AddScaled(rest, datTimeManager::GetInvSeconds());
		return true;
	}
	case phLevel::STATE_INACTIVE:
		index = Level->Indices[levelIndex];
		collider = Level->ActivateInactive(index);
		break;
	case phLevel::STATE_ACTIVE:
		collider = Level->GetCollider(levelIndex);
		break;
	default:
		return false;
	}
	if (collider && collider->InertialCS) {
		float colliderMass = collider->InertialCS->Mass;
		float share = colliderMass / (colliderMass + mass);
		force.Scale(share);
		collider->ApplyForce(force, position, true);
		return true;
	}
	return false;
}

// 14 variants. Differs in the operand order of the three products of rest.Scale.
// 0x005860C0
void phSimulator::ApplyImpulse(int levelIndex, const Vector3 &impulse, const Vector3 &position, int part)
{
	phCollider *collider;
	int index;
	switch (Level->States[levelIndex]) {
	case phLevel::STATE_STATIC: {
		float impulse2 = impulse.Mag2();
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

// 10 variants. The same instructions with other registers (this in edi, inst in ebp, instA in ebx).
// 0x00586A10
void phSimulator::FUN_00586a10(phImpact *impact)
{
	phCollider collider;
	collider.SetInst(0);
	phInertialCS inertialCS;
	phInst *inst;
	if (impact->ColliderA) {
		inst = impact->InstB;
	} else if (impact->ColliderB) {
		inst = impact->GetInstA(-1);
	} else {
		phInst *instA = impact->GetInstA(-1);
		phInst *instB = impact->InstB;
		bool isAStatic = Level->States[instA->LevelIndex] == phLevel::STATE_STATIC;
		if (isAStatic && Level->States[instB->LevelIndex] == phLevel::STATE_STATIC) {
			// Try the one that breaks more easily first.
			inst = instB;
			if (((phInstBreakable *)instA)->Virtual20() <= ((phInstBreakable *)instB)->Virtual20()) {
				inst = instA;
				instA = instB;
			}
			if (BreakInst(impact, (phInstBreakable *)inst)) {
				FUN_005816c0(inst, &inertialCS, &collider, impact);
				inst = instA;
			} else if (BreakInst(impact, (phInstBreakable *)instA)) {
				FUN_005816c0(instA, &inertialCS, &collider, impact);
			} else {
				impact->NumContacts = 0;
				return;
			}
		} else {
			phInst *other;
			if (isAStatic) {
				inst = instA;
				other = instB;
			} else {
				inst = instB;
				other = instA;
			}
			int index = other->LevelIndex;
			if (Level->States[index] != phLevel::STATE_INACTIVE) {
				if (BreakInst(impact, (phInstBreakable *)inst)) {
					FUN_005816c0(inst, &inertialCS, &collider, impact);
					inst = 0;
				} else {
					impact->NumContacts = 0;
					return;
				}
			} else {
				// A level index where the function wants that of the inactive object.
				Level->ActivateInactive(index);
				impact->ReplaceInst(Level->GetCollider(index), other);
			}
		}
	}
	FUN_00586300(impact, false);
	if (impact->NumContacts > 0) {
		phInst *broken = collider.Inst;
		if (broken) {
			impact->ReplaceCollider(&collider, broken);
			FUN_00586370(broken, impact);
		}
		if (inst && TryToBreak((phInstBreakable *)inst, impact, 0.0f))
			FUN_00586370(inst, impact);
	}
}

// 11 variants. All instructions are equal except the operand order of one product: retail loads the seconds (0x006797CC) and multiplies with InvSamples (0x00674098), ours is the other way round with either order in the source.
// 0x005871D0
void phSimulator::Virtual0C()
{
	phImpact impact;
	SampleSeconds = datTimeManager::GetSeconds();
	if (phContact::AreContactsEnabled()) {
		if (phContact::GetNumSamples() <= 1) {
			ContactMgr->SetCMOversampleTime(datTimeManager::GetSeconds());
			phContact::Unknown6C9028 = 1;
		} else {
			ContactMgr->SetCMOversampleTime(datTimeManager::GetSeconds() * phContact::GetInvSamples());
			phContact::Unknown6C9028 = phContact::GetNumSamples();
		}
	}
	for (int index = Level->GetFirstActive(); index != phInst::NoLevelIndex; index = Level->GetNextActive()) {
		phCollider *collider = Level->GetActiveCollider(index);
		phSleep *sleep = collider->Sleep;
		if (!sleep || sleep->IsAwake() || sleep->GetUnknown10()) {
			Vector3 center;
			float radius;
			collider->GetSphere(center, radius);
			int types = collider->Inst->GetArchetype()->GetIncludeFlags();
			bool isAsleep = sleep && !sleep->IsAwake() && sleep->GetUnknown10();
			if (isAsleep)
				types = 0x18;
			if (Level->CullSphere(center, radius, types)) {
				int i;
				for (i = Level->NumCulledActive - 1; i >= 0; i--) {
					phCollider *other = Level->GetCulledCollider(i);
					// Two that are awake are tested once.
					if (collider > other || (other->Sleep && !other->Sleep->IsAwake())) {
						int held;
						if (phContact::AreContactsEnabled() && collider->IsSlow && other->IsSlow
							&& ContactMgr->TestHeldContact(collider, other, held)) {
							ContactMgr->CalcHeldContacts(collider, other, held);
						} else {
							impact.Init(collider, other);
							impact.SetUnknown08(!collider->IsSlow || !other->IsSlow);
							if (impact.FindContacts()) {
								if (phContact::AreContactsEnabled() && collider->IsSlow && other->IsSlow)
									ContactMgr->AddHeldContact(&impact);
								Virtual14(&impact);
							}
						}
					}
				}
				for (i = Level->NumCulledInactive - 1; i >= 0; i--) {
					phInst *inst = Level->GetCulledInactiveInst(i);
					impact.Init(collider, inst, inst->GetArchetype()->GetBound());
					impact.SetUnknown08(!collider->IsSlow || inst->HasOwnMatrix());
					if (impact.FindContacts()) {
						int inactiveIndex = Level->GetCulledInactive(i);
						impact.SetCollider(Level->ActivateInactive(inactiveIndex));
						Virtual14(&impact);
					} else {
						Level->GetCulledInactive(i);
					}
				}
				for (i = Level->NumCulledStatic - 1; i >= 0; i--) {
					phInst *inst = Level->GetCulledStaticInst(i);
					if (!isAsleep || inst->HasOwnMatrix()) {
						impact.Init(collider, inst, inst->GetArchetype()->GetBound());
						impact.SetUnknown08(!collider->IsSlow || inst->HasOwnMatrix());
						if (impact.FindContacts())
							FUN_00586c00(&impact);
					}
				}
				// All fixed objects together are one impact.
				impact.Reset();
				impact.SetColliderB(collider);
				for (i = Level->NumCulledFixed - 1; i >= 0 && !impact.IsFull(); i--) {
					phInst *inst = Level->GetCulledFixedInst(i);
					int held;
					if (phContact::AreContactsEnabled() && collider->IsSlow
						&& ContactMgr->TestHeldContact(collider, inst, held)) {
						ContactMgr->CalcHeldContacts(collider, inst, held);
					} else {
						impact.SetUnknown08(!collider->IsSlow);
						impact.SetInstA(inst, inst->GetArchetype()->GetBound());
						bool isFlipped = impact.SortBounds();
						int first = impact.NumOldContacts;
						bool isHit = impact.FindContacts();
						if (isFlipped)
							impact.Flip(first);
						impact.SetContactInsts();
						impact.StartContacts();
						if (isHit && phContact::AreContactsEnabled() && collider->IsSlow)
							ContactMgr->AddHeldContact(&impact);
					}
				}
				if (impact.NumContacts > 0) {
					impact.FUN_005c3560();
					Virtual14(&impact);
				}
			}
		}
	}
	if (Unknown20 > 0)
		FUN_00586d00(&impact);
	if (NumCollisions > 0)
		FUN_00586eb0(&impact);
}

// 5 variants. What the function does: computes the impulses of all contacts together, or with fewer of them if that is not possible (a guess). Equal but for two places: velocity has the stack slot of angImpulse in retail (12 bytes less; using angImpulse itself gives other loads), and the squares of offset are added up in another order, with y2 kept in inertia.c.z.
// 0x00585970
void phSimulator::FUN_00585970(phImpact *impact, bool useFriction)
{
	// What the contacts have to do for both objects to move as one.
	Vector3 impulse, angImpulse;
	bool isA = true;
	if (!impact->ColliderA) {
		isA = false;
		phInst *inst = impact->GetInstA(-1);
		inst->GetLocalVelocity(inst->Matrix.d, impulse);
		impulse.Scale(impact->ColliderB->InertialCS->Mass);
		impulse.Subtract(impact->ColliderB->InertialCS->Momentum);
		angImpulse.Negate(impact->ColliderB->InertialCS->AngMomentum);
	} else if (!impact->ColliderB) {
		impact->InstB->GetLocalVelocity(impact->InstB->Matrix.d, impulse);
		impulse.Scale(impact->ColliderA->InertialCS->Mass);
		impulse.Subtract(impact->ColliderA->InertialCS->Momentum);
		angImpulse.Negate(impact->ColliderA->InertialCS->AngMomentum);
	} else {
		Matrix34 inertiaA, inertiaB;
		impact->ColliderA->InertialCS->GetInertiaMatrix(inertiaA);
		impact->ColliderB->InertialCS->GetInertiaMatrix(inertiaB);
		Vector3 velocity(impact->ColliderA->InertialCS->Velocity);
		velocity.Subtract(impact->ColliderB->InertialCS->Velocity);
		Vector3 offset(impact->ColliderB->InertialCS->Matrix.d);
		offset.Subtract(impact->ColliderA->InertialCS->Matrix.d);
		Vector3 momentum;
		momentum.Cross(velocity, offset);
		float mass = impact->GetMass();
		momentum.Scale(mass);
		Vector3 momentumA(impact->ColliderA->InertialCS->AngVelocity);
		momentumA.Dot3x3(inertiaA);
		momentum.Add(momentumA);
		Vector3 momentumB(impact->ColliderB->InertialCS->AngVelocity);
		momentumB.Dot3x3(inertiaB);
		momentum.Add(momentumB);
		Matrix34 inertia;
		float y2 = offset.y * offset.y;
		float z2 = offset.z * offset.z;
		float x2 = offset.x * offset.x;
		inertia.a.x = z2 + y2;
		inertia.a.y = -(offset.x * offset.y);
		inertia.a.z = -(offset.x * offset.z);
		inertia.b.x = inertia.a.y;
		inertia.b.y = x2 + z2;
		inertia.b.z = -(offset.y * offset.z);
		inertia.c.x = inertia.a.z;
		inertia.c.y = inertia.b.z;
		inertia.c.z = x2 + y2;
		inertia.Scale(mass);
		inertia.FUN_00606470(inertiaA);
		inertia.FUN_00606470(inertiaB);
		Vector3 angVelocity(inertia.SolveSVD(momentum));
		impulse.Cross(angVelocity, offset);
		impulse.Add(velocity);
		impulse.Scale(-mass);
		angImpulse.Dot3x3(angVelocity, inertiaA);
		angImpulse.Subtract(momentumA);
	}
	if (FUN_00583ab0(impact, impulse, angImpulse, isA)) {
		bool isDone;
		if (FUN_00581790(impact))
			isDone = FUN_005818a0(impact);
		else
			isDone = RemovePullingContacts(impact);
		if (isDone)
			return;
	}
	if (impact->NumContacts > 2)
		FUN_00585970(impact, useFriction);
	else if (impact->NumContacts == 2)
		FUN_00585120(impact, useFriction);
	else if (impact->NumContacts == 1)
		FUN_00580d40(impact, 0, 1.0f, useFriction);
}
