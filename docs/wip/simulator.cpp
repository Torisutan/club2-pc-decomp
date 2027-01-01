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

// 8 versions (9 compiles with one that failed); needs #include "ph/phmath.h". 586 instructions in both, 22 lines of the comparison differ: only the order
// of the terms in the y and z rows of matrixAB.Transform3x3(a.Impulse, change), in c1 and in the x row of matrixBB.Transform3x3(b.PushA, changeBB).
// The impulses at both points of an impact with two contacts at once.
// 0x00585120
void phSimulator::FUN_00585120(phImpact *impact, bool useFriction)
{
	phImpactContact &a = impact->Contacts[0];
	phImpactContact &b = impact->Contacts[1];
	// How an impulse at the second index changes the velocity at the first.
	Matrix34 matrixAA, matrixAB, matrixBA, matrixBB;
	impact->GetInvMassMatrix(0, matrixAA, -1);
	impact->GetInvMassMatrix(0, matrixAB, 1);
	impact->GetInvMassMatrix(1, matrixBA, 0);
	impact->GetInvMassMatrix(1, matrixBB, -1);
	Vector3 velocityA, velocityB;
	impact->GetVelocities(0, velocityA, velocityB);
	Vector3 changeA;
	changeA.Subtract(velocityB, velocityA);
	impact->GetVelocities(1, velocityA, velocityB);
	Vector3 changeB;
	changeB.Subtract(velocityB, velocityA);

	Matrix34 inverse, matrix, product;
	if (inverse.Inverse3x3(matrixBB)) {
		Vector3 change;
		matrix.Dot3x3(inverse, matrixBA);
		matrix.Transform3x3(changeB, change);
		change.Negate();
		change.Add(changeA);
		product.Dot3x3(matrixAB, matrix);
		matrix.Subtract3x3(matrixAA, product);
		a.Impulse.Set(matrix.SolveSVD(change));
		matrixAB.Transform3x3(a.Impulse, change);
		change.Negate();
		change.Add(changeB);
		inverse.Transform3x3(change, b.Impulse);
	} else if (inverse.Inverse3x3(matrixAA)) {
		Vector3 change;
		matrix.Dot3x3(inverse, matrixAB);
		matrix.Transform3x3(changeA, change);
		change.Negate();
		change.Add(changeB);
		product.Dot3x3(matrixBA, matrix);
		matrix.Subtract3x3(matrixBB, product);
		b.Impulse.Set(matrix.SolveSVD(change));
		matrixBA.Transform3x3(b.Impulse, change);
		change.Negate();
		change.Add(changeA);
		inverse.Transform3x3(change, a.Impulse);
	}

	if (FUN_00581790(impact)) {
		// Friction does not hold them: only along the directions that are now in PushA.
		Vector3 changeAA, changeAB, changeBA, changeBB;
		matrixAA.Transform3x3(a.PushA, changeAA);
		float a1 = changeAA.Dot(a.Normal);
		matrixBA.Transform3x3(b.PushA, changeBA);
		float b1 = changeBA.Dot(a.Normal);
		float c1 = -changeA.Dot(a.Normal);
		matrixAB.Transform3x3(a.PushA, changeAB);
		float a2 = changeAB.Dot(b.Normal);
		matrixBB.Transform3x3(b.PushA, changeBB);
		float b2 = changeBB.Dot(b.Normal);
		float c2 = -changeB.Dot(b.Normal);
		float x, y;
		if (FUN_005cef90(a1, b1, c1, a2, b2, c2, &x, &y)
			&& !(fabsf(-x * a1 - y * b1 - c1) > fabsf(c1) * 0.04f)
			&& !(fabsf(-x * a2 - y * b2 - c2) > fabsf(c2) * 0.04f)
			&& x >= 0.0f && y >= 0.0f) {
			a.Impulse.Scale(a.PushA, x);
			b.Impulse.Scale(b.PushA, y);
			return;
		}
		if (a.Depth < b.Depth)
			impact->RemoveContact(0);
		else
			impact->RemoveContact(1);
		FUN_00580d40(impact, 0, 1.0f, useFriction);
	} else {
		if (a.Normal.Dot(a.Impulse) >= 0.0f) {
			if (b.Normal.Dot(b.Impulse) >= 0.0f)
				return;
			impact->RemoveContact(1);
			FUN_00580d40(impact, 0, 1.0f, useFriction);
		} else {
			impact->RemoveContact(0);
			FUN_00580d40(impact, 0, 1.0f, useFriction);
		}
	}
}

// 9 compiles (one failed); needs #include "vector/mathutil.h". 1,002 instructions against 995, 189 lines of the comparison differ: retail adds the squares of Dist2
// in the order x, y, z (this z, y, x), keeps 1 / count on the FPU stack and in memory, and has the cross product of rest and axis in three separate slots.
// Factors for the vectors with this sum of products with the values; whether there are some. 0x005CF1A0, for ph/phmath.h.
bool FUN_005cf1a0(const float *values, float sum, int count, float *factors, const Vector3 *vectors, Vector3 *total);

// The impulses at all contacts that give this impulse and this angular impulse together. Where that is not possible it only leaves
// the two contacts that are furthest apart.
// 0x00583AB0
bool phSimulator::FUN_00583ab0(phImpact *impact, const Vector3 &impulse, const Vector3 &angImpulse, bool isA)
{
	Vector3 offsets[phImpact::MaxContacts];
	float distances[phImpact::MaxContacts];
	float solution[phImpact::MaxContacts];
	Vector3 total(ORIGIN);
	Vector3 center;
	int count = impact->NumContacts;
	int i;
	if (isA) {
		impact->BoundA->GetWorldCentroid(*impact->MatrixA, center);
		for (i = 0; i < count; i++) {
			offsets[i].Subtract(impact->Contacts[i].PositionA, center);
			total.Add(offsets[i]);
		}
	} else {
		impact->BoundB->GetWorldCentroid(*impact->MatrixB, center);
		for (i = 0; i < count; i++) {
			offsets[i].Subtract(impact->Contacts[i].PositionB, center);
			total.Add(offsets[i]);
		}
	}
	Vector3 rest(impulse);
	rest.Scale(1.0f / (float)count);
	Vector3 share(rest);
	rest.Cross(total);
	rest.Add(angImpulse);
	float tolerance = ::Max(0.001f, ::Min(angImpulse.Mag2(), impulse.Mag2() * total.Mag2()) * 1e-6f);
	if (rest.Mag2() > tolerance) {
		for (i = 0; i < count; i++)
			distances[i] = offsets[i].Dot(rest);
		bool isSolved = false;
		Vector3 axis;
		if (FUN_005cf1a0(distances, 0.0f, count, solution, offsets, &axis)) {
			float mag2 = axis.Mag2();
			float sum = 0.0f;
			float sum2 = 0.0f;
			for (i = 0; i < count; i++) {
				sum += solution[i] * distances[i];
				sum2 += solution[i];
			}
			float limit = mag2 * 0.001f;
			if (!(fabsf(sum) > limit || fabsf(sum2) > limit) && mag2 > 1e-12f) {
				axis.Scale(1.0f / mag2);
				rest.Cross(axis);
				for (i = 0; i < count; i++)
					impact->Contacts[i].Impulse.AddScaled(share, rest, solution[i]);
				isSolved = true;
			}
		}
		if (!isSolved) {
			float furthest2 = -FLT_MAX;
			int first = -1;
			for (i = 0; i < count; i++) {
				float distance2 = offsets[i].Mag2();
				if (distance2 > furthest2) {
					furthest2 = distance2;
					first = i;
				}
			}
			furthest2 = -FLT_MAX;
			int second = -1;
			for (i = 0; i < count; i++) {
				if (i != first) {
					float distance2 = offsets[i].Dist2(offsets[first]);
					if (distance2 > furthest2) {
						furthest2 = distance2;
						second = i;
					}
				}
			}
			for (i = 0; i < count; i++) {
				if (i != first && i != second) {
					impact->RemoveContact(i);
					if (i < first)
						first--;
					if (i < second)
						second--;
					i--;
					count--;
				}
			}
			return false;
		}
	} else {
		for (i = 0; i < count; i++)
			impact->Contacts[i].Impulse.Set(share);
	}
	if (!isA) {
		for (i = 0; i < count; i++)
			impact->Contacts[i].Impulse.Negate();
	}
	return true;
}

// 10 compiles (two of them failed). 2,272 instructions against 2,264, frame 0x574 against 0x5C0, 1,946 lines of the comparison differ, most of them registers and stack places:
// retail keeps the impact in ebp and the count in edi, ours the other way round for the impact. All blocks and their order are as in retail.
// The loop over the contacts that fills xs, ys and limits is only left as it is (not unrolled by 4) with impact->NumContacts as its limit; with count the compiler unrolled it in
// every version. Not tried: count in the other loops after that, and the vectors of that loop (retail has the torque of B in the place at esp+0x6C).
#include <float.h>
#include "ph/impact.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include "vector/matrix44.h"
// 0x005CF8C0, for ph/phmath.h.
bool FUN_005cf8c0(const float *xs, float totalX, const float *ys, float totalY, int count, float *forces, float tolerance,
	const float *limits);

// Only until matrix44.h declares SolveSVD (0x0060AC80, docs/wip/matrix44.cpp): the variable gradient is a Matrix44 then.
class SolvableMatrix44 : public Matrix44 {
public:
	Vector4 SolveSVD(const Vector4 &v) const;
};

// The impulses at all contacts that stop the objects there: PushA has the direction of each, the unknowns are their sizes. Where there
// is no solution without a pull it removes one contact (or all but the four that are the furthest apart) and returns false.
// 0x005818A0
bool phSimulator::FUN_005818a0(phImpact *impact)
{
	int count = impact->NumContacts;
	int i, j;
	if (count == 3) {
		Matrix34 gradient;
		Vector3 speeds;
		for (i = 0; i < 3; i++) {
			Vector3 velocityA, velocity;
			impact->GetVelocities(i, velocityA, velocity);
			velocity.Subtract(velocityA);
			speeds[i] = impact->Contacts[i].Normal.Dot(velocity);
			Vector3 &row = (&gradient.a)[i];
			for (j = 0; j < 3; j++) {
				Matrix34 matrix;
				Vector3 change;
				impact->GetInvMassMatrix(j, matrix, i);
				matrix.Transform3x3(impact->Contacts[j].PushA, change);
				row[j] = impact->Contacts[i].Normal.Dot(change);
			}
		}
		Vector3 sizes(gradient.SolveSVD(speeds));
		if (sizes.x >= 0.0f && sizes.y >= 0.0f && sizes.z >= 0.0f) {
			impact->Contacts[0].Impulse.Scale(impact->Contacts[0].PushA, sizes.x);
			impact->Contacts[1].Impulse.Scale(impact->Contacts[1].PushA, sizes.y);
			impact->Contacts[2].Impulse.Scale(impact->Contacts[2].PushA, sizes.z);
			return true;
		}
		impact->RemoveContact(FUN_0060fbc0(sizes.x, sizes.y, sizes.z));
		return false;
	}

	Vector3 normal;
	impact->GetNormal(normal, 0, true);
	bool isFlat = true;
	for (i = 0; i < count; i++) {
		if (normal.Dot(impact->Contacts[i].Normal) < 0.96f)
			isFlat = false;
	}
	if (isFlat) {
		// All forces have almost the same direction: their sum and their moments around two axes in the plane are known.
		phCollider *collider = impact->ColliderA;
		if (!collider)
			collider = impact->ColliderB;
		Vector3 center;
		center.Set(collider->Matrix->d);
		Vector3 flattest(ORIGIN);
		int flattestIndex = -1;
		float leastRatio = 2.0f;
		Vector3 offset;
		for (i = 0; i < count; i++) {
			if (impact->ColliderA)
				offset.Set(impact->Contacts[i].PositionA);
			else
				offset.Set(impact->Contacts[i].PositionB);
			offset.Subtract(center);
			float distance2 = offset.Mag2();
			float height = offset.Dot(normal);
			float height2 = height * height;
			if (height2 < distance2 * leastRatio) {
				flattestIndex = i;
				leastRatio = height2 / distance2;
				flattest.Set(offset);
			}
		}
		Vector3 axis, side;
		flattest.Cross(normal);
		axis.Normalize(flattest);
		side.Cross(normal, axis);
		Vector3 velocityA, velocity;
		impact->GetVelocities(flattestIndex, velocityA, velocity);
		velocity.Subtract(velocityA);
		Vector3 turn;
		if (impact->ColliderB)
			turn.Set(impact->ColliderB->InertialCS->AngVelocity);
		else
			turn.Zero();
		if (impact->ColliderA)
			turn.Subtract(impact->ColliderA->InertialCS->AngVelocity);
		float speed = velocity.Dot(normal);
		float turnAxis = turn.Dot(axis);
		float turnSide = turn.Dot(side);
		Matrix34 invInertiaA, invInertiaB;
		float invMassA, invMassB;
		if (impact->ColliderA) {
			impact->ColliderA->InertialCS->GetInverseInertiaMatrix(invInertiaA);
			invMassA = impact->ColliderA->InertialCS->InvMass;
		} else {
			invInertiaA.Zero();
			invMassA = 0.0f;
		}
		if (impact->ColliderB) {
			impact->ColliderB->InertialCS->GetInverseInertiaMatrix(invInertiaB);
			invMassB = impact->ColliderB->InertialCS->InvMass;
		} else {
			invInertiaB.Zero();
			invMassB = 0.0f;
		}
		Vector3 centerB(ORIGIN);
		if (impact->ColliderB)
			centerB.Set(impact->ColliderB->Matrix->d);
		float share = 1.0f / count;
		float sumX = 0.0f;
		float sumY = 0.0f;
		float forces[phImpact::MaxContacts], xs[phImpact::MaxContacts], ys[phImpact::MaxContacts], limits[phImpact::MaxContacts];
		for (i = 0; i < impact->NumContacts; i++) {
			Vector3 turnChange, change;
			if (impact->ColliderA) {
				Vector3 torque;
				offset.Subtract(impact->Contacts[i].PositionA, center);
				torque.Cross(offset, impact->Contacts[i].PushA);
				invInertiaA.Transform3x3(torque);
				turnChange.Set(torque);
				change.Scale(impact->Contacts[i].PushA, invMassA);
				change.x += torque.y * offset.z - torque.z * offset.y;
				change.y += torque.z * offset.x - torque.x * offset.z;
				change.z += torque.x * offset.y - torque.y * offset.x;
			} else {
				turnChange.Zero();
				change.Zero();
			}
			if (impact->ColliderB) {
				Vector3 torque;
				offset.Subtract(impact->Contacts[i].PositionB, centerB);
				torque.Cross(offset, impact->Contacts[i].PushA);
				invInertiaB.Transform3x3(torque);
				change.AddScaled(impact->Contacts[i].PushA, invMassB);
				change.x += torque.y * offset.z - torque.z * offset.y;
				change.y += torque.z * offset.x - torque.x * offset.z;
				change.z += torque.x * offset.y - torque.y * offset.x;
				turnChange.Add(torque);
			}
			limits[i] = 1.0f / normal.Dot(change);
			xs[i] = axis.Dot(turnChange) * limits[i];
			ys[i] = side.Dot(turnChange) * limits[i];
			sumX += xs[i];
			sumY += ys[i];
		}
		float meanSpeed = share * speed;
		float totalX = turnAxis - sumX * share * speed;
		float totalY = turnSide - sumY * share * speed;
		if (FUN_005cf8c0(xs, totalX, ys, totalY, count, forces, meanSpeed, limits)) {
			float resultX = 0.0f;
			float resultY = 0.0f;
			float resultForce = 0.0f;
			for (i = 0; i < count; i++) {
				resultX += xs[i] * forces[i];
				resultY += ys[i] * forces[i];
				resultForce += forces[i];
			}
			float absX = fabsf(totalX);
			float absY = fabsf(totalY);
			if (fabsf(resultX - totalX) <= absX * 0.04f && fabsf(resultY - totalY) <= absY * 0.04f
				&& fabsf(resultForce) <= (absX + absY) * 0.04f) {
				for (i = 0; i < count; i++) {
					forces[i] = (meanSpeed + forces[i]) * limits[i];
					impact->Contacts[i].Impulse.Scale(impact->Contacts[i].PushA, forces[i]);
				}
				return true;
			}
		}
		if (count > 4) {
			// Without the one that is the least deep.
			float leastDepth = FLT_MAX;
			int index = -1;
			for (i = 0; i < count; i++) {
				if (impact->Contacts[i].Depth < leastDepth) {
					leastDepth = impact->Contacts[i].Depth;
					index = i;
				}
			}
			impact->RemoveContact(index);
			return false;
		}
	} else if (count > 4) {
		// Only the fastest contact stays and three others, as far as possible from it and from each other.
		Vector3 fastest(ORIGIN);
		int first = -1;
		bool isA = impact->ColliderA != 0;
		float mostSpeed = -FLT_MAX;
		for (i = 0; i < count; i++) {
			Vector3 velocityA, velocity;
			impact->GetVelocities(i, velocityA, velocity);
			velocity.Subtract(velocityA);
			float speed = velocity.Dot(impact->Contacts[i].Normal);
			if (speed > mostSpeed) {
				mostSpeed = speed;
				first = i;
				if (isA)
					fastest.Set(impact->Contacts[i].PositionA);
				else
					fastest.Set(impact->Contacts[i].PositionB);
			}
		}
		if (isA)
			fastest.Subtract(impact->ColliderA->Matrix->d);
		else
			fastest.Subtract(impact->ColliderB->Matrix->d);

		Vector3 offset, opposite;
		int second = -1;
		float least = FLT_MAX;
		for (i = 0; i < count; i++) {
			if (i != first) {
				if (isA)
					offset.Subtract(impact->Contacts[i].PositionA, impact->ColliderA->Matrix->d);
				else
					offset.Subtract(impact->Contacts[i].PositionB, impact->ColliderB->Matrix->d);
				float distance = offset.Dot(fastest);
				if (distance < least) {
					second = i;
					least = distance;
					opposite.Set(offset);
				}
			}
		}

		Vector3 across, sideways;
		int third = -1;
		least = FLT_MAX;
		across.Cross(fastest, opposite);
		bool isPlane = across.Mag2() > 0.1f ? true : false;
		for (i = 0; i < count; i++) {
			if (i != first && i != second) {
				if (isA)
					offset.Subtract(impact->Contacts[i].PositionA, impact->ColliderA->Matrix->d);
				else
					offset.Subtract(impact->Contacts[i].PositionB, impact->ColliderB->Matrix->d);
				float distance;
				if (isPlane)
					distance = fabsf(across.Dot(offset));
				else
					distance = fabsf(offset.Dot(fastest)) + fabsf(opposite.Dot(offset));
				if (distance < least) {
					third = i;
					least = distance;
					sideways.Set(offset);
				}
			}
		}

		int fourth = -1;
		least = FLT_MAX;
		for (i = 0; i < count; i++) {
			if (i != first && i != second && i != third) {
				if (isA)
					offset.Subtract(impact->Contacts[i].PositionA, impact->ColliderA->Matrix->d);
				else
					offset.Subtract(impact->Contacts[i].PositionB, impact->ColliderB->Matrix->d);
				float distance = offset.Dot(sideways);
				if (distance < least) {
					fourth = i;
					least = distance;
				}
			}
		}
		for (i = 0; i < impact->NumContacts; i++) {
			if (i != first && i != second && i != third && i != fourth) {
				impact->RemoveContact(i);
				i--;
				if (first > i)
					first--;
				if (second > i)
					second--;
				if (third > i)
					third--;
				if (fourth > i)
					fourth--;
			}
		}
	}

	// Four contacts.
	SolvableMatrix44 gradient;
	Vector4 speeds, sizes, result;
	speeds.Zero();
	for (i = 0; i < 4; i++) {
		Vector3 velocityA, velocity;
		impact->GetVelocities(i, velocityA, velocity);
		velocity.Subtract(velocityA);
		(&speeds.x)[i] = velocity.Dot(impact->Contacts[i].Normal);
		Vector4 &row = (&gradient.a)[i];
		for (j = 0; j < 4; j++) {
			Matrix34 matrix;
			Vector3 change;
			impact->GetInvMassMatrix(j, matrix, i);
			matrix.Transform3x3(impact->Contacts[j].PushA, change);
			(&row.x)[j] = change.Dot(impact->Contacts[i].Normal);
		}
	}
	sizes = gradient.SolveSVD(speeds);
	gradient.Transform(sizes, result);
	bool isSolved = true;
	for (i = 0; i < 4; i++) {
		if (fabsf((&result.x)[i] - (&speeds.x)[i]) > fabsf((&speeds.x)[i]) * 0.04f)
			isSolved = false;
	}
	if (isSolved && sizes.x >= 0.0f && sizes.y >= 0.0f && sizes.z >= 0.0f && sizes.w >= 0.0f) {
		impact->Contacts[0].Impulse.Scale(impact->Contacts[0].PushA, sizes.x);
		impact->Contacts[1].Impulse.Scale(impact->Contacts[1].PushA, sizes.y);
		impact->Contacts[2].Impulse.Scale(impact->Contacts[2].PushA, sizes.z);
		impact->Contacts[3].Impulse.Scale(impact->Contacts[3].PushA, sizes.w);
		return true;
	}
	impact->RemoveContact(FUN_0060fc10(sizes.x, sizes.y, sizes.z, sizes.w));
	return false;
}

// Was in src/ behind a comment that hid it from match.py: not exact.
// An instance broke: its pieces get what is left of the impulse.
// 0x00586370
void phSimulator::FUN_00586370(phInst *inst, phImpact *impact)
{
	int count = impact->NumContacts;
	float total2 = impact->GetTotalImpulse(inst).Mag2();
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
			for (int i = 0; i < impact->NumContacts; i++)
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
			phCollider *broken = BrokenColliders[i];
			Vector3 impulse(collider.InertialCS->Matrix.d);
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
