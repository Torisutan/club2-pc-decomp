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

// Same bytes. Left out because of the cast of Level: the second argument of phInst::Break is the level (phLevel *), declared as
// int. The fix changes ph/inst.h, instbreakable.cpp, mcbanger/banger.h and mcped/pedinst.h/.cpp at the same time; then this
// function goes back without the cast.
// 0x00581010
bool phSimulator::BreakInst(phImpact *impact, phInstBreakable *inst)
{
	phBreakResult result;
	if (inst->Break(impact, (int)Level, result)) {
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
