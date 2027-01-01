// phLevelSimple::Init at 0x0058E0F0, belongs in src/age/ph/levelSimple.cpp before 0x0058E4B0.
// Not exact: the behaviour is the same, but the loop over the active objects gets other registers (retail keeps zero in ebp and
// walks two pointers, to the object and to its own collider), and that moves the registers of the three loops before it.
#include "ph/levelSimple.h"
#include "ph/phmath.h"
#include "core/new.h"
#include "core/output.h"
#include <string.h>

// 0x0058E0F0
void phLevelSimple::Init()
{
	phLevel::Init();
	AllocRooms();
	MaxObjects = MaxFixed + MaxStatic + MaxInactive + MaxActive;
#line 322
	States = NEW unsigned char[MaxObjects];
	Indices = NEW unsigned short[MaxObjects];
	FreeIndices = NEW unsigned short[MaxObjects];

	Fixed = NEW phLevelInst[MaxFixed];
	Static = NEW phLevelInst[MaxStatic];
	Inactive = NEW phLevelInst[MaxInactive];
	Active = NEW phLevelCollider[MaxActive];
	Moving = NEW unsigned short[MaxActive];
	IsMoving = NEW unsigned char[(MaxActive + 7) / 8];

	int i;
	for (i = 0; i < MaxObjects; i++) {
		FreeIndices[i] = i;
		States[i] = STATE_NONEXISTANT;
		Indices[i] = 0xffff;
	}
	NumObjects = 0;
	for (i = 0; i < MaxFixed; i++)
		ReleaseFixed(&Fixed[i]);
	NumFixed = 0;
	for (i = 0; i < MaxStatic; i++)
		ReleaseStatic(&Static[i]);
	NumStatic = 0;
	for (i = 0; i < MaxInactive; i++)
		ReleaseInactive(&Inactive[i]);
	NumInactive = 0;
	for (i = 0; i < MaxActive; i++)
		ReleaseActive(&Active[i]);
	NumActive = 0;
	NumAsleep = 0;
	NumMoving = 0;
	memset(IsMoving, 0, (MaxActive + 7) >> 3);
	NumRemovedActive = 0;
	NumRemovedInactive = 0;
	NumRemovedStatic = 0;
	NumRemovedFixed = 0;
	Unknown9C[0] = 0;
	Unknown9C[1] = 0;
	Unknown9C[2] = 0;
	Unknown9C[3] = 0;
	Unknown9C[4] = 0;
	Unknown9C[5] = 0;
	Unknown9C[6] = 0;
	Unknown9C[7] = 0;
	IsInitialized = true;
}


// 0x00479C40
// Only two needless fxch before the sum of the two radii differ.
void mcSimulator::FUN_00479c40()
{
	phCollider *colliders[mcRacerList::MaxRacers];
	bool isBike[mcRacerList::MaxRacers];
	int count = 0;
	for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
		if (PLAYERMGR->IsValid(i)) {
			mcCar *car = PLAYERMGR->GetPlayer(i)->GetCar();
			if (car->GetModel() && !car->GetModel()->UnknownA161) {
				colliders[count] = car->GetSim()->Collider;
				isBike[count] = car->GetSim()->IsBike();
				count++;
			}
		}
	}
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		mcCar *car = OPPONENTMGR->GetOpponent(i)->GetCar();
		if (car->GetModel() && !car->GetModel()->UnknownA161) {
			colliders[count] = car->GetSim()->Collider;
			isBike[count] = car->GetSim()->IsBike();
			count++;
		}
	}

	// Each car is an ellipsoid.
	for (int i = 0; i < count; i++) {
		phInertialCS *a = colliders[i]->InertialCS;
		Vector3 radiiA;
		if (isBike[i])
			radiiA.Set(0.3f, 0.5f, 0.9f);
		else
			radiiA.Set(0.85f, 0.6f, 1.65f);
		for (int j = i + 1; j < count; j++) {
			phInertialCS *b = colliders[j]->InertialCS;
			Vector3 radiiB;
			if (isBike[j])
				radiiB.Set(0.3f, 0.5f, 0.9f);
			else
				radiiB.Set(0.85f, 0.6f, 1.65f);

			Vector3 direction;
			direction.Subtract(b->GetMatrix().d, a->GetMatrix().d);
			float distance = direction.Mag();
			direction.InvScale(distance);
			if (distance < 3.2f) {
				Vector3 directionA;
				directionA.Dot3x3Transpose(direction, a->GetMatrix());
				directionA.Abs(directionA);
				Vector3 directionB;
				directionB.Dot3x3Transpose(direction, b->GetMatrix());
				directionB.Abs(directionB);
				Vector3 pointA;
				Vector3 pointB;
				GetEllipsoidPoint(pointA, radiiA, directionA);
				GetEllipsoidPoint(pointB, radiiB, directionB);
				float minDistance = pointB.Mag() + pointA.Mag();
				if (distance < minDistance) {
					Vector3 push;
					push.Subtract(b->GetMatrix().d, a->GetMatrix().d);
					push.Normalize();
					float half = (minDistance - distance) * 0.5f;
					push.Scale(half);
					b->Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
					push.Negate();
					a->Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
				}
			}
		}
	}
}

// 72 lines. 5 variants: the player's index as a local of its own (unsigned char) and the flags as a local: no better than 70.
// 0x0047A110
// Another load of the player's index (retail reads the byte once and extends it twice) and another place of push edi; the rest follows from these.
void mcSimulator::Virtual04(phImpact *impact)
{
	if (IsDeepWater(impact)) {
		if (impact->ColliderB) {
			mcCar *car = (mcCar *)impact->ColliderB->Inst;
			if (car->Flags & 4) {
				vehSplash *splash = car->GetSim()->Fluid;
				if (splash && !splash->IsActive()) {
					if (!car->IsOpponent) {
						mcRaceBase *race = RACEMGR->Race;
						if (CurrentRace.NumViews < 2 && !IsDropRace(race->Type) && !NETMGR->IsActive() && !race->Players[car->Player].Finished) {
							hudSplashMgr *message = GetPlayer(car->Player)->GetHud()->GetSplash();
							message->SetText(hudSplashMgr::LOSE, STRINGTABLE.Get("hud_you_lose")->GetText());
							message->Start(hudSplashMgr::LOSE);
						}
					}
					Vector3 position;
					impact->FUN_0059ff70(position);
					splash->WaterLevel = position.y;
					splash->Activate();
					if (splash->IsActive()) {
						car->GetSim()->ProbeFlags &= ~1;
						Vector3 impulse(0.0f, 1e8f, 0.0f);
						mcCarDamage *damage = car->GetDamage();
						damage->DamageScale = 1.0f;
						damage->Unknown4C = 1.0f;
						car->GetDamage()->AddDamage(1e7f);
						car->GetDamage()->Hit(position, impulse, impact->ColliderB, true, true);
						if (car->GetFeedback() && !GAMESTATE->PausedLocally)
							car->GetFeedback()->Play(3);
					}
				}
			}
		}
		impact->NumContacts = 0;
		return;
	}

	phInst *inst = 0;
	if (impact->ColliderA) {
		if (impact->ColliderB) {
			if (ImpulseScale != 1.0f && impact->ColliderA->Inst->Flags & 4 && impact->ColliderB->Inst->Flags & 4) {
				for (int i = impact->NumContacts - 1; i >= 0; i--)
					impact->Contacts[i].Impulse.Scale(ImpulseScale);
			}
		} else
			inst = impact->ColliderA->Inst;
	} else if (impact->ColliderB)
		inst = impact->ColliderB->Inst;
		if (inst && inst->Archetype->TypeFlags & 0x200 && inst->Flags & 0x18) {
			mcBanger *banger = inst->Flags & 8 ? (mcBanger *)inst : ((mcBangerPart *)inst)->Parent;
			if (banger)
				banger->PlayImpactSound(impact, inst);
		}
	phSimulator::Virtual04(impact);
}

// Our name.
inline float Square(float a)
{
	return a * a;
}

// Our name.
inline float Distance2(const Vector3 &a, const Vector3 &b)
{
	float x = a.x - b.x;
	float y = a.y - b.y;
	float z = a.z - b.z;
	return x * x + y * y + z * z;
}

// Not exact, 12 variants: retail calls Matrix34::UnTransform for the fixed objects, we expand it like the others; and the order
// of the terms in three sums.
// 0x0058A280
bool phLevelSimple::TestPoint(const Vector3 &point, phIntersection *intersection, const phInst *ignore, int includeFlags)
{
	const Matrix34 *hitMatrix = 0;
	intersection->Distance = 2.0f;
	intersection->Inst = 0;
	intersection->Depth = FLT_MAX;
	CullRoomsSphere(point, 0.0f);
	int isFixed = includeFlags & CULL_FIXED;
	int isInactive = includeFlags & CULL_INACTIVE;
	int isActive = includeFlags & CULL_ACTIVE;
	int isStatic = includeFlags & CULL_STATIC;
	Vector3 center;
	Vector3 local;
	phIntersection hit;
	for (int i = 0; i < NumCulledRooms; i++) {
		int room = CulledRooms[i];
		if (isFixed) {
			for (phLevelInst *entry = Rooms[room].GetFirstFixed(Fixed); entry; entry = entry->GetNext(Fixed)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					if (Distance2(inst->Matrix.d, point) < Square(bound->GetOverhang())) {
						bound->GetWorldOffset(inst->Matrix, center);
						if (Distance2(center, point) < Square(bound->GetRadius())) {
							inst->Matrix.UnTransform(point, local);
							if (bound->TestPoint(local, &hit) && hit.Depth < intersection->Depth) {
								*intersection = hit;
								intersection->Inst = inst;
								hitMatrix = &inst->Matrix;
							}
						}
					}
				}
			}
		}
		if (isActive) {
			for (phLevelCollider *entry = Rooms[room].GetFirstActive(Active); entry; entry = entry->GetNext(Active)) {
				phCollider *collider = entry->Collider;
				const phArchetype *archetype = collider->Inst->Archetype;
				if (collider->Inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					if (Distance2(collider->Matrix->d, point) < Square(bound->GetOverhang())) {
						bound->GetWorldOffset(*collider->Matrix, center);
						if (Distance2(center, point) < Square(bound->GetRadius())) {
							collider->Matrix->UnTransform(point, local);
							if (bound->TestPoint(local, &hit) && hit.Depth < intersection->Depth) {
								*intersection = hit;
								intersection->Inst = collider->Inst;
								hitMatrix = collider->Matrix;
							}
						}
					}
				}
			}
		}
		if (isInactive) {
			for (phLevelInst *entry = Rooms[room].GetFirstInactive(Inactive); entry; entry = entry->GetNext(Inactive)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					if (Distance2(inst->Matrix.d, point) < Square(bound->GetOverhang())) {
						bound->GetWorldOffset(inst->Matrix, center);
						if (Distance2(center, point) < Square(bound->GetRadius())) {
							inst->Matrix.UnTransform(point, local);
							if (bound->TestPoint(local, &hit) && hit.Depth < intersection->Depth) {
								*intersection = hit;
								intersection->Inst = inst;
								hitMatrix = &inst->Matrix;
							}
						}
					}
				}
			}
		}
		if (isStatic) {
			for (phLevelInst *entry = Rooms[room].GetFirstStatic(Static); entry; entry = entry->GetNext(Static)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					if (Distance2(inst->Matrix.d, point) < Square(bound->GetOverhang())) {
						bound->GetWorldOffset(inst->Matrix, center);
						if (Distance2(center, point) < Square(bound->GetRadius())) {
							inst->Matrix.UnTransform(point, local);
							if (bound->TestPoint(local, &hit) && hit.Depth < intersection->Depth) {
								*intersection = hit;
								intersection->Inst = inst;
								hitMatrix = &inst->Matrix;
							}
						}
					}
				}
			}
		}
	}
	if (hitMatrix) {
		intersection->Transform(*hitMatrix);
		return true;
	}
	return false;
}

// Not exact, 16 variants: only the order of the terms in three sums of UnTransform (EndPos.x of the fixed objects, both x of
// the static ones).
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x0058AA10
bool phLevelSimple::TestSegment(const phSegment *segment, phIntersection *intersection, const phInst *ignore, int includeFlags)
{
	phSegment world = *segment;
	// a segment that is almost parallel to an axis becomes parallel
	if (world.StartPos.x != world.EndPos.x && fabsf(world.StartPos.x - world.EndPos.x) < 0.00001f)
		world.EndPos.x = world.StartPos.x;
	if (world.StartPos.y != world.EndPos.y && fabsf(world.StartPos.y - world.EndPos.y) < 0.00001f)
		world.EndPos.y = world.StartPos.y;
	if (world.StartPos.z != world.EndPos.z && fabsf(world.StartPos.z - world.EndPos.z) < 0.00001f)
		world.EndPos.z = world.StartPos.z;
	const Matrix34 *hitMatrix = 0;
	intersection->Distance = 2.0f;
	intersection->Inst = 0;
	CullRoomsSegment(world.StartPos, world.EndPos);
	int isFixed = includeFlags & CULL_FIXED;
	int isInactive = includeFlags & CULL_INACTIVE;
	int isActive = includeFlags & CULL_ACTIVE;
	int isStatic = includeFlags & CULL_STATIC;
	Vector3 center;
	phSegment local;
	local.Flag = 0;
	for (int i = 0; i < NumCulledRooms; i++) {
		int room = CulledRooms[i];
		if (isFixed) {
			for (phLevelInst *entry = Rooms[room].GetFirstFixed(Fixed); entry; entry = entry->GetNext(Fixed)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(inst->Matrix, center);
					float radius = bound->GetRadius();
					if (TestSphereToSegment(center, radius, world)) {
						const Matrix34 &matrix = inst->Matrix;
						matrix.UnTransform(world.StartPos, local.StartPos);
						matrix.UnTransform(world.EndPos, local.EndPos);
						if (bound->TestSegment(&local, intersection, intersection->Distance)) {
							intersection->Inst = inst;
							hitMatrix = &inst->Matrix;
						}
					}
				}
			}
		}
		if (isActive) {
			for (phLevelCollider *entry = Rooms[room].GetFirstActive(Active); entry; entry = entry->GetNext(Active)) {
				phCollider *collider = entry->Collider;
				const phArchetype *archetype = collider->Inst->Archetype;
				if (collider->Inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(*collider->Matrix, center);
					float radius = bound->GetRadius();
					if (TestSphereToSegment(center, radius, world)) {
						const Matrix34 &matrix = *collider->Matrix;
						local.Flag = world.Flag;
						matrix.UnTransform(world.StartPos, local.StartPos);
						matrix.UnTransform(world.EndPos, local.EndPos);
						if (bound->TestSegment(&local, intersection, intersection->Distance)) {
							intersection->Inst = collider->Inst;
							hitMatrix = collider->Matrix;
						}
					}
				}
			}
		}
		if (isInactive) {
			for (phLevelInst *entry = Rooms[room].GetFirstInactive(Inactive); entry; entry = entry->GetNext(Inactive)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(inst->Matrix, center);
					float radius = bound->GetRadius();
					if (TestSphereToSegment(center, radius, world)) {
						const Matrix34 &matrix = inst->Matrix;
						matrix.UnTransform(world.StartPos, local.StartPos);
						matrix.UnTransform(world.EndPos, local.EndPos);
						if (bound->TestSegment(&local, intersection, intersection->Distance)) {
							intersection->Inst = inst;
							hitMatrix = &inst->Matrix;
						}
					}
				}
			}
		}
		if (isStatic) {
			for (phLevelInst *entry = Rooms[room].GetFirstStatic(Static); entry; entry = entry->GetNext(Static)) {
				phInst *inst = entry->Inst;
				const phArchetype *archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					const phBound *bound = archetype->Bound;
					bound->GetWorldOffset(inst->Matrix, center);
					float radius = bound->GetRadius();
					if (TestSphereToSegment(center, radius, world)) {
						const Matrix34 &matrix = inst->Matrix;
						matrix.UnTransform(world.StartPos, local.StartPos);
						matrix.UnTransform(world.EndPos, local.EndPos);
						if (bound->TestSegment(&local, intersection, intersection->Distance)) {
							intersection->Inst = inst;
							hitMatrix = &inst->Matrix;
						}
					}
				}
			}
		}
	}
	if (hitMatrix) {
		intersection->Transform(*hitMatrix);
		return true;
	}
	return false;
}

// 8 compiles, with #include "ph/phmath.h" and NumCulledRooms not static (that alone puts its comparison after the three stores into
// intersection, here and very likely in TestSphere above). 18 of 709 lines differ: in the active, inactive and static blocks the x row of
// localDirection adds x, y, z in retail and z, y, x here; the fixed block is the same.
// Round 8: the body of UnTransform3x3, the order of the locals and a local matrix in every block do not change the 18 lines.
// 0x0058BF70
bool phLevelSimple::TestSweptSphere(const Vector3 &start, const Vector3 &end, float radius, phIntersection *intersection,
	const phInst *ignore, int includeFlags, bool isSweep)
{
	Vector3 direction;
	float length;
	Matrix34 box;
	FUN_005ce950(start, end, box, direction, &length);
	bool isHit = false;
	const Matrix34 *hitMatrix = 0;
	float sphereRadius = length * 0.5f + radius;
	CullRoomsHotdog(start, end, radius);
	int isFixed = includeFlags & CULL_FIXED;
	int isInactive = includeFlags & CULL_INACTIVE;
	int isActive = includeFlags & CULL_ACTIVE;
	int isStatic = includeFlags & CULL_STATIC;
	intersection->Depth = -0.1f;
	intersection->Inst = 0;
	intersection->Distance = 2.0f;
	Vector3 localStart, localDirection, position, normal;
	float depth;
	const phArchetype *archetype;
	for (int i = 0; i < NumCulledRooms; i++) {
		int room = CulledRooms[i];
		if (isFixed) {
			for (phLevelInst *entry = Rooms[room].GetFirstFixed(Fixed); entry; entry = entry->GetNext(Fixed)) {
				phInst *inst = entry->Inst;
				if (inst != ignore && (inst->Archetype->TypeFlags & includeFlags)) {
					if (FUN_005880f0(box.d, sphereRadius, inst, inst->Matrix, includeFlags)) {
						const phBound *bound = inst->Archetype->Bound;
						const Matrix34 &matrix = inst->Matrix;
						matrix.UnTransform(start, localStart);
						matrix.UnTransform3x3(direction, localDirection);
						if (bound->TestHotdog(localStart, localDirection, radius, length, position, normal, depth, isSweep)
							&& depth > intersection->Depth) {
							intersection->Inst = inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &matrix;
						}
					}
				}
			}
		}
		if (isActive) {
			for (phLevelCollider *entry = Rooms[room].GetFirstActive(Active); entry; entry = entry->GetNext(Active)) {
				phCollider *collider = entry->Collider;
				archetype = collider->Inst->Archetype;
				if (collider->Inst != ignore && (archetype->TypeFlags & includeFlags)) {
					if (FUN_005880f0(box.d, sphereRadius, collider->Inst, collider->GetMatrix(), includeFlags)) {
						const Matrix34 &matrix = collider->GetMatrix();
						const phBound *bound = archetype->Bound;
						matrix.UnTransform(start, localStart);
						matrix.UnTransform3x3(direction, localDirection);
						if (bound->TestHotdog(localStart, localDirection, radius, length, position, normal, depth, isSweep)
							&& depth > intersection->Depth) {
							intersection->Inst = collider->Inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &matrix;
						}
					}
				}
			}
		}
		if (isInactive) {
			for (phLevelInst *entry = Rooms[room].GetFirstInactive(Inactive); entry; entry = entry->GetNext(Inactive)) {
				phInst *inst = entry->Inst;
				archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					if (FUN_005880f0(box.d, sphereRadius, inst, inst->Matrix, includeFlags)) {
						const phBound *bound = archetype->Bound;
						inst->Matrix.UnTransform(start, localStart);
						inst->Matrix.UnTransform3x3(direction, localDirection);
						if (bound->TestHotdog(localStart, localDirection, radius, length, position, normal, depth, isSweep)
							&& depth > intersection->Depth) {
							intersection->Inst = inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &inst->Matrix;
						}
					}
				}
			}
		}
		if (isStatic) {
			for (phLevelInst *entry = Rooms[room].GetFirstStatic(Static); entry; entry = entry->GetNext(Static)) {
				phInst *inst = entry->Inst;
				archetype = inst->Archetype;
				if (inst != ignore && (archetype->TypeFlags & includeFlags)) {
					if (FUN_005880f0(box.d, sphereRadius, inst, inst->Matrix, includeFlags)) {
						const phBound *bound = archetype->Bound;
						inst->Matrix.UnTransform(start, localStart);
						inst->Matrix.UnTransform3x3(direction, localDirection);
						if (bound->TestHotdog(localStart, localDirection, radius, length, position, normal, depth, isSweep)
							&& depth > intersection->Depth) {
							intersection->Inst = inst;
							intersection->Part = 0;
							intersection->Index = 0;
							intersection->Position = position;
							intersection->Normal = normal;
							intersection->Depth = depth;
							isHit = true;
							hitMatrix = &inst->Matrix;
						}
					}
				}
			}
		}
	}
	if (isHit)
		intersection->Transform(*hitMatrix);
	return isHit;
}
