#include "ph/levelSimple.h"
#include "core/new.h"
#include "core/output.h"
#include <math.h>

// A bit is on for each message or drawing that is wanted. Our name.
enum { DEBUG_EVERYWHERE = 1 };
static int DebugFlags = ~0;

static const float DefaultRoomSize = 200.0f;

static int ActiveCursor = phLevelRoom::EMPTY;
Vector3 phLevelSimple::DefaultWorldMin(-999.9f, -999.9f, -999.9f);
Vector3 phLevelSimple::DefaultWorldMax(999.9f, 999.9f, 999.9f);

// 0x00588950
phLevelRoom::phLevelRoom()
{
	for (int i = 0; i < NumLists; i++)
		First[i] = EMPTY;
}

// 0x00589230
phLevelSimple::phLevelSimple()
{
	MaxFixed = 0x2000;
	MaxStatic = 0x2000;
	MaxActive = 0x400;
	MaxInactive = 0x1000;
	InitRooms(DefaultWorldMin, DefaultWorldMax, DefaultRoomSize);
	IsUpdating = false;
	MaxRoomOverhang = 0.0f;
	NumActiveAtStart = 0xffff;
}

// 0x0058DA60
phLevelSimple::~phLevelSimple()
{
	phLevelSimple::Shutdown();
}

// 0x00589290
void phLevelSimple::AllocRooms()
{
	NumWorldRooms = (MaxRoomX - MinRoomX + 1) * (MaxRoomZ - MinRoomZ + 1);
	NumRooms = NumWorldRooms + NumSpecialRooms;
#line 459
	Rooms = NEW phLevelRoom[NumRooms];
}

// 0x005879C0
void phLevelSimple::FreeRooms()
{
	delete[] Rooms;
	Rooms = 0;
}

// 0x00587B10
void phLevelSimple::UpdateRoomOverhang(float overhang)
{
	if (overhang > MaxRoomOverhang) {
		MaxRoomOverhang = overhang;
		if (RoomSize * 0.5f < overhang) {
			Errorf("phLevelSimple:UpdateRoomOverhang - MaxRoomOverhang has exceeded 1/2 room width; movable object is too big");
			MaxRoomOverhang = RoomSize * 0.5f;
		}
	}
}

// 0x005877A0
int phLevelSimple::CalcRoomIndex(const Vector3 &position) const
{
	if (position.x <= WorldMax.x && position.z <= WorldMax.z && position.x >= WorldMin.x && position.z >= WorldMin.z) {
		int x = (int)floor((position.x - WorldMin.x) * InvRoomSize);
		int z = (int)floor((position.z - WorldMin.z) * InvRoomSize);
		return x * (MaxRoomZ - MinRoomZ + 1) + z + NumSpecialRooms;
	}
	Errorf("phLevelSimple::CalcRoomIndex - outside of world: %f %f %f", position.x, position.y, position.z);
	return REMOVED_ROOM;
}

// 0x005891E0
int phLevelSimple::CalcRoomIndex(const phLevelInst *inst) const
{
	const phInst *object = inst->Inst;
	const phArchetype *archetype = object->Archetype;
	if (archetype && archetype->Bound) {
		Vector3 center;
		archetype->Bound->GetWorldOffset(object->Matrix, center);
		return CalcRoomIndex(center);
	}
	return CalcRoomIndex(object->GetPosition());
}

// 0x00587A10
void phLevelSimple::KeepAwake(int levelIndex)
{
	phLevelCollider &collider = Active[Indices[levelIndex]];
	collider.OwnCollider.Sleep = 0;
	collider.StaysAwake = true;
}

// 0x00587A40
unsigned short phLevelSimple::GetFreeIndex()
{
	unsigned short &top = FreeIndices[MaxObjects - NumObjects - 1];
	unsigned short index = top;
	top = 0xffff;
	NumObjects++;
	return index;
}

// 0x00587A70
void phLevelSimple::ReleaseIndex(unsigned short index)
{
	unsigned short free = MaxObjects - NumObjects;
	FreeIndices[free] = index;
	NumObjects--;
}

// 0x00587AA0
void phLevelSimple::DeleteAll()
{
	for (int i = 0; i < MaxObjects; i++) {
		if (States[i] != STATE_NONEXISTANT)
			DeleteObject(i);
	}
}

// 0x00587AD0
void phLevelSimple::DeleteInst(phInst *inst)
{
	if (inst->IsBreakable()) {
		int startIndex = ((phInstBreakable *)inst)->StartLevelIndex;
		int index = inst->LevelIndex;
		if (startIndex != phInst::NoLevelIndex && startIndex != index)
			PutBack(index, startIndex);
	}
	DeleteObject(inst->LevelIndex);
}

// 0x00587F40
int phLevelSimple::GetFirstActive()
{
	ActiveCursor = 0xffff;
	return GetNextActive();
}

// 0x00588050
int phLevelSimple::GetRoom(int levelIndex) const
{
	if (levelIndex >= 0 && levelIndex < MaxObjects) {
		switch (States[levelIndex]) {
		case STATE_ACTIVE:
		case STATE_ASLEEP:
			return Active[Indices[levelIndex]].Room;
		case STATE_INACTIVE:
			return Inactive[Indices[levelIndex]].Room;
		case STATE_STATIC:
			return Static[Indices[levelIndex]].Room;
		case STATE_FIXED:
			return Fixed[Indices[levelIndex]].Room;
		case STATE_NONEXISTANT:
			return -1;
		}
	}
	return -1;
}

// 0x004791C0
bool phLevelSimple::IsRemoved(int levelIndex)
{
	return GetRoom(levelIndex) == REMOVED_ROOM;
}

// 0x00588200
void phLevelSimple::ResetCullRoom()
{
	Unknown70 = 0;
	Unknown74 = 0;
	CullRoomX = 0;
	CullRoomZ = 0;
}

// 0x0058A110
phInst *phLevelSimple::GetNextCulled()
{
	while (CullRoomZ <= MaxCullRoomZ) {
		while (CullRoomX <= MaxCullRoomX) {
			phInst *inst = FUN_00589f80();
			if (inst)
				return inst;
			CullRoomX++;
		}
		CullRoomZ++;
		CullRoomX = MinCullRoomX;
	}
	return 0;
}

// 0x00588370
bool phLevelSimple::Deactivate(int levelIndex)
{
	if (States[levelIndex] == STATE_ACTIVE || States[levelIndex] == STATE_ASLEEP) {
		DeactivateActive(Indices[levelIndex]);
		return true;
	}
	return false;
}

// 0x005883A0
phCollider *phLevelSimple::Activate(int levelIndex)
{
	if (States[levelIndex] == STATE_INACTIVE)
		return ActivateInactive(Indices[levelIndex]);
	if (States[levelIndex] == STATE_STATIC)
		return ActivateStatic(Indices[levelIndex]);
	return 0;
}

// 0x005883F0
void phLevelSimple::StartUpdate()
{
	NumActiveAtStart = NumActive;
	IsUpdating = true;
}

// 0x0058D9F0
void phLevelSimple::EndUpdate()
{
	IsUpdating = false;
	for (int i = GetFirstActive(); i != 0xffff; i = GetNextActive()) {
		phLevelCollider *collider = &Active[i];
		if (States[collider->Collider->LevelIndex] == STATE_ACTIVE && collider->Unknown07)
			DeactivateActive(i);
		else if (States[collider->Collider->LevelIndex] == STATE_ASLEEP) {
			DetachAsleep(collider);
			AttachActive(collider);
		}
	}
	NumActiveAtStart = 0xffff;
}

// 0x00589500
phLevelInst *phLevelSimple::GetFreeInactive()
{
	return Rooms->TakeInst(phLevelRoom::INACTIVE_LIST, Inactive);
}

// 0x00589520
phLevelCollider *phLevelSimple::GetFreeActive()
{
	return Rooms->TakeActive(Active);
}

// 0x00589560
phLevelInst *phLevelSimple::GetFreeFixed()
{
	return Rooms->TakeInst(phLevelRoom::FIXED_LIST, Fixed);
}

// 0x00589580
phLevelInst *phLevelSimple::GetFreeStatic()
{
	return Rooms->TakeInst(phLevelRoom::STATIC_LIST, Static);
}

// 0x005895A0
void phLevelSimple::DetachAsleep(phLevelCollider *collider)
{
	if (collider->Room >= EVERYWHERE_ROOM)
		NumAsleep--;
	else if (collider->Room == REMOVED_ROOM)
		NumRemovedActive--;
	else if (collider->Room == phLevelRoom::EMPTY)
		return;
	Rooms[collider->Room].RemoveAsleep(collider, Active);
}

// 0x005895F0
void phLevelSimple::DetachActive(phLevelCollider *collider)
{
	if (collider->Room >= EVERYWHERE_ROOM)
		NumActive--;
	else if (collider->Room == REMOVED_ROOM)
		NumRemovedActive--;
	else if (collider->Room == phLevelRoom::EMPTY)
		return;
	Rooms[collider->Room].RemoveActive(collider, Active);
}

// 0x00589640
void phLevelSimple::DetachInactive(phLevelInst *inst)
{
	if (inst->Room >= EVERYWHERE_ROOM)
		NumInactive--;
	else if (inst->Room == REMOVED_ROOM)
		NumRemovedInactive--;
	else if (inst->Room == phLevelRoom::EMPTY)
		return;
	Rooms[inst->Room].RemoveInactive(inst, Inactive);
}

// 0x00589690
void phLevelSimple::DetachFixed(phLevelInst *inst)
{
	if (inst->Room >= EVERYWHERE_ROOM)
		NumFixed--;
	else if (inst->Room == REMOVED_ROOM)
		NumRemovedFixed--;
	else if (inst->Room == phLevelRoom::EMPTY)
		return;
	Rooms[inst->Room].RemoveFixed(inst, Fixed);
}

// 0x005896E0
void phLevelSimple::DetachStatic(phLevelInst *inst)
{
	if (inst->Room >= EVERYWHERE_ROOM)
		NumStatic--;
	else if (inst->Room == REMOVED_ROOM)
		NumRemovedStatic--;
	else if (inst->Room == phLevelRoom::EMPTY)
		return;
	Rooms[inst->Room].RemoveStatic(inst, Static);
}

// 0x0058CB10
void phLevelSimple::ReleaseInactive(phLevelInst *inst)
{
	inst->Inst = 0;
	inst->Room = phLevelRoom::EMPTY;
	Rooms[FREE_ROOM].AddInactive(inst, Inactive, FREE_ROOM);
}

// 0x0058CB70
void phLevelSimple::ReleaseFixed(phLevelInst *inst)
{
	inst->Inst = 0;
	inst->Room = phLevelRoom::EMPTY;
	Rooms[FREE_ROOM].AddFixed(inst, Fixed, FREE_ROOM);
}

// 0x0058CBD0
void phLevelSimple::ReleaseStatic(phLevelInst *inst)
{
	inst->Inst = 0;
	inst->Room = phLevelRoom::EMPTY;
	Rooms[FREE_ROOM].AddStatic(inst, Static, FREE_ROOM);
}

// 0x0058CC30
void phLevelSimple::AttachActive(phLevelCollider *collider)
{
	int room = CalcRoomIndex(collider->Collider->GetMatrix().d);
	unsigned short index = collider - Active;
	if (room == REMOVED_ROOM) {
		Warningf("phLevelSimple:AttachActive - removing");
		Rooms[REMOVED_ROOM].AddActive(collider, Active, room);
		States[collider->Collider->LevelIndex] = STATE_ACTIVE;
		Indices[collider->Collider->LevelIndex] = index;
		NumRemovedActive++;
		return;
	}
	if (IsUpdating) {
		Rooms[room].AddAsleep(collider, Active, room);
		States[collider->Collider->LevelIndex] = STATE_ASLEEP;
		NumAsleep++;
	} else {
		Rooms[room].AddActive(collider, Active, room);
		States[collider->Collider->LevelIndex] = STATE_ACTIVE;
		NumActive++;
	}
	Indices[collider->Collider->LevelIndex] = index;
	if (!HasMoved(index)) {
		Moving[NumMoving] = index;
		NumMoving++;
		SetMoved(index);
	}
}

// 0x0058CD70
void phLevelSimple::AttachInactive(phLevelInst *inst)
{
	int room = CalcRoomIndex(inst->Inst->GetPosition());
	if (room == REMOVED_ROOM) {
		Warningf("phLevelSimple:AttachInactive - removing");
		Rooms[REMOVED_ROOM].AddInactive(inst, Inactive, room);
		NumRemovedInactive++;
		return;
	}
	Rooms[room].AddInactive(inst, Inactive, room);
	States[inst->Inst->LevelIndex] = STATE_INACTIVE;
	Indices[inst->Inst->LevelIndex] = inst - Inactive;
	NumInactive++;
}

// 0x0058CE10
void phLevelSimple::AttachFixed(phLevelInst *inst)
{
	int room = CalcRoomIndex(inst);
	if (room == REMOVED_ROOM) {
		Warningf("phLevelSimple:AttachFixed - removing");
		Rooms[REMOVED_ROOM].AddFixed(inst, Fixed, room);
		NumRemovedFixed++;
		return;
	}
	float overhang;
	if (FUN_00587b70(room, inst->Inst, &overhang)) {
		room = EVERYWHERE_ROOM;
		if (DebugFlags & DEBUG_EVERYWHERE)
			Warningf("phLevelSimple:AttachFixed - object put into EVERYWHERE_ROOM");
	} else
		UpdateRoomOverhang(overhang);
	Rooms[room].AddFixed(inst, Fixed, room);
	NumFixed++;
}

// 0x0058CEC0
void phLevelSimple::AttachStatic(phLevelInst *inst, bool canOverhang)
{
	int room = CalcRoomIndex(inst);
	if (room == REMOVED_ROOM) {
		Warningf("phLevelSimple:AttachStatic - removing");
		Rooms[REMOVED_ROOM].AddStatic(inst, Static, room);
		NumRemovedStatic++;
		return;
	}
	if (canOverhang) {
		float overhang;
		if (FUN_00587b70(room, inst->Inst, &overhang)) {
			room = EVERYWHERE_ROOM;
			if (DebugFlags & DEBUG_EVERYWHERE)
				Warningf("phLevelSimple:AttachStatic - object put into EVERYWHERE_ROOM");
		}
	}
	Rooms[room].AddStatic(inst, Static, room);
	NumStatic++;
}

// 0x0058CF60
int phLevelSimple::AddFixedObject(phInst *inst)
{
	phLevelInst *fixed = GetFreeFixed();
	if (fixed) {
		unsigned short levelIndex = GetFreeIndex();
		fixed->Inst = inst;
		inst->LevelIndex = levelIndex;
		States[levelIndex] = STATE_FIXED;
		Indices[levelIndex] = fixed - Fixed;
		AttachFixed(fixed);
		return levelIndex;
	}
	Errorf("phLevelSimple:AddFixedObject - ran out of fixed objects");
	inst->LevelIndex = phInst::NoLevelIndex;
	return phInst::NoLevelIndex;
}

// 0x0058D100
int phLevelSimple::AddStaticObject(phInst *inst, bool canOverhang)
{
	phLevelInst *object = GetFreeStatic();
	if (object) {
		unsigned short levelIndex = GetFreeIndex();
		object->Inst = inst;
		inst->LevelIndex = levelIndex;
		((phInstBreakable *)object->Inst)->StartLevelIndex = levelIndex;
		States[levelIndex] = STATE_STATIC;
		Indices[levelIndex] = object - Static;
		AttachStatic(object, canOverhang);
		UpdateRoomOverhang(object->Inst->Archetype->Bound->GetOverhang());
		return levelIndex;
	}
	Errorf("phLevelSimple:AddStaticObject - ran out of static objects");
	inst->LevelIndex = phInst::NoLevelIndex;
	return phInst::NoLevelIndex;
}

// 0x0058D1A0
void phLevelSimple::DisableFixed(phLevelInst *inst)
{
	DetachFixed(inst);
	Rooms[REMOVED_ROOM].AddFixed(inst, Fixed, REMOVED_ROOM);
	NumRemovedFixed++;
}

// 0x0058D210
void phLevelSimple::DisableActive(phLevelCollider *collider)
{
	DetachActive(collider);
	Rooms[REMOVED_ROOM].AddActive(collider, Active, REMOVED_ROOM);
	NumRemovedActive++;
}

// 0x0058D280
void phLevelSimple::DisableAsleep(phLevelCollider *collider)
{
	DetachAsleep(collider);
	Rooms[REMOVED_ROOM].AddActive(collider, Active, REMOVED_ROOM);
	NumRemovedActive++;
}

// 0x0058D2F0
void phLevelSimple::DisableInactive(phLevelInst *inst)
{
	DetachInactive(inst);
	Rooms[REMOVED_ROOM].AddInactive(inst, Inactive, REMOVED_ROOM);
	NumRemovedInactive++;
}

// 0x0058D360
void phLevelSimple::DisableStatic(phLevelInst *inst)
{
	DetachStatic(inst);
	Rooms[REMOVED_ROOM].AddStatic(inst, Static, REMOVED_ROOM);
	NumRemovedStatic++;
}

// 0x0058D3D0
void phLevelSimple::DisableObject(int levelIndex)
{
	switch (States[levelIndex]) {
	case STATE_ACTIVE:
		DisableActive(&Active[Indices[levelIndex]]);
		break;
	case STATE_ASLEEP:
		DisableAsleep(&Active[Indices[levelIndex]]);
		break;
	case STATE_INACTIVE:
		DisableInactive(&Inactive[Indices[levelIndex]]);
		break;
	case STATE_STATIC:
		DisableStatic(&Static[Indices[levelIndex]]);
		break;
	case STATE_FIXED:
		DisableFixed(&Fixed[Indices[levelIndex]]);
		break;
	case STATE_NONEXISTANT:
		Quitf("phLevelSimple:DisableObject - States[%d] == STATE_NONEXISTANT", levelIndex);
		break;
	}
}

// 0x0058DF20
void phLevelSimple::DisableStatic(int index)
{
	DisableStatic(&Static[index]);
}

// 0x0058D650
void phLevelSimple::UpdateActive(phLevelCollider *collider)
{
	if (CalcRoomIndex(collider->Collider->GetMatrix().d) != collider->Room) {
		DetachActive(collider);
		AttachActive(collider);
	}
}

// 0x0058D690
void phLevelSimple::UpdateInactive(phLevelInst *inst)
{
	if (CalcRoomIndex(inst->Inst->GetPosition()) != inst->Room) {
		DetachInactive(inst);
		AttachInactive(inst);
	}
}

// 0x0058D6D0
void phLevelSimple::UpdateStatic(phLevelInst *inst)
{
	if (inst->Room != REMOVED_ROOM && CalcRoomIndex(inst) != inst->Room) {
		DetachStatic(inst);
		AttachStatic(inst, false);
	}
}

// 0x0058D710
void phLevelSimple::UpdateFixed(phLevelInst *inst)
{
	DetachFixed(inst);
	AttachFixed(inst);
}

// 0x0058D730
void phLevelSimple::UpdateObject(int levelIndex)
{
	if (levelIndex >= 0 && levelIndex < MaxObjects) {
		switch (States[levelIndex]) {
		case STATE_ACTIVE:
			UpdateActive(&Active[Indices[levelIndex]]);
			break;
		case STATE_INACTIVE:
			UpdateInactive(&Inactive[Indices[levelIndex]]);
			break;
		case STATE_FIXED:
			UpdateFixed(&Fixed[Indices[levelIndex]]);
			break;
		case STATE_STATIC:
			UpdateStatic(&Static[Indices[levelIndex]]);
			break;
		}
	}
}

// 0x0058DFD0
void phLevelSimple::UpdateActive(int index)
{
	UpdateActive(&Active[index]);
}

// 0x0058DFF0
void phLevelSimple::UpdateStatic(int index)
{
	UpdateStatic(&Static[index]);
}

// 0x0058E010
void phLevelSimple::UpdateFixed(int index)
{
	UpdateFixed(&Fixed[index]);
}

// 0x0058DF40
void phLevelSimple::UpdateAllActive()
{
	for (int i = EVERYWHERE_ROOM; i < NumRooms; i++) {
		phLevelCollider *next;
		for (phLevelCollider *collider = Rooms[i].GetFirstActive(Active); collider; collider = next) {
			next = collider->GetNext(Active);
			UpdateActive(collider);
		}
	}
}

// 0x0058DDC0
void phLevelSimple::ReleaseActive(phLevelCollider *collider)
{
	if (collider->InactiveInst)
		ReleaseInactive(collider->InactiveInst);
	collider->Collider = &collider->OwnCollider;
	collider->StaysAwake = false;
	collider->Unknown07 = false;
	collider->InactiveInst = 0;
	collider->Room = phLevelRoom::EMPTY;
	Rooms[FREE_ROOM].AddActive(collider, Active, FREE_ROOM);
}

// 0x0058DE40
int phLevelSimple::AddActiveObject(phCollider *collider, bool disabled)
{
	phLevelCollider *object = GetFreeActive();
	if (object) {
		unsigned short levelIndex = GetFreeIndex();
		collider->LevelIndex = levelIndex;
		if (collider->Inst)
			collider->Inst->LevelIndex = levelIndex;
		object->Collider = collider;
		object->StaysAwake = true;
		object->Unknown07 = false;
		phLevelInst *inactive = GetFreeInactive();
		inactive->Inst = object->Collider->Inst;
		object->InactiveInst = inactive;
		if (disabled) {
			DisableActive(object);
			States[levelIndex] = STATE_ACTIVE;
			Indices[levelIndex] = object - Active;
		} else {
			UpdateRoomOverhang(object->Collider->Inst->Archetype->Bound->GetOverhang());
			AttachActive(object);
		}
		return levelIndex;
	}
	Errorf("phLevelSimple:AddActiveObject(phCollider) - ran out of active objects");
	collider->LevelIndex = phInst::NoLevelIndex;
	return phInst::NoLevelIndex;
}

// 0x0058E030
bool phLevelSimple::DeactivateActive(int index)
{
	phLevelCollider *collider = &Active[index];
	if (IsUpdating) {
		if (!collider->StaysAwake) {
			collider->Unknown07 = true;
			return true;
		}
		return false;
	}
	DetachActive(collider);
	phLevelInst *inst = collider->InactiveInst;
	collider->InactiveInst = 0;
	AttachInactive(inst);
	States[inst->Inst->LevelIndex] = STATE_INACTIVE;
	Indices[inst->Inst->LevelIndex] = inst - Inactive;
	ReleaseActive(collider);
	return true;
}

// 0x0058E4B0
void phLevelSimple::PutBack(int index, int startIndex)
{
	phLevelInst *object = &Static[Indices[startIndex]];
	if (index != startIndex) {
		switch (States[index]) {
		case STATE_ACTIVE: {
			phLevelCollider *collider = &Active[Indices[index]];
			collider->Collider->LevelIndex = phInst::NoLevelIndex;
			DetachActive(collider);
			ReleaseActive(collider);
			break;
		}
		case STATE_ASLEEP: {
			phLevelCollider *collider = &Active[Indices[index]];
			collider->Collider->LevelIndex = phInst::NoLevelIndex;
			DetachAsleep(collider);
			ReleaseActive(collider);
			break;
		}
		case STATE_INACTIVE: {
			phLevelInst *inst = &Inactive[Indices[index]];
			DetachInactive(inst);
			ReleaseInactive(inst);
			break;
		}
		default:
			Quitf("phLevelSimple:Reset() - bad static broken state");
			break;
		}
		object->Inst->LevelIndex = ((phInstBreakable *)object->Inst)->StartLevelIndex;
		States[index] = STATE_NONEXISTANT;
		Indices[index] = 0xffff;
		ReleaseIndex(index);
	}
	DetachStatic(object);
	AttachStatic(object, false);
}

// 0x0058CA10
void phLevelSimple::Shutdown()
{
	phLevel::Shutdown();
	if (IsInitialized) {
		FreeRooms();
		delete[] States;
		States = 0;
		delete[] Indices;
		Indices = 0;
		delete[] FreeIndices;
		FreeIndices = 0;
		delete[] Fixed;
		Fixed = 0;
		delete[] Static;
		Static = 0;
		delete[] Inactive;
		Inactive = 0;
		delete[] Active;
		Active = 0;
		delete[] Moving;
		Moving = 0;
		delete[] IsMoving;
		IsMoving = 0;
	}
	IsInitialized = false;
}

// 0x00587880
void phLevelSimple::InitRooms(const Vector3 &worldMin, const Vector3 &worldMax, float roomSize)
{
	RoomSize = roomSize;
	InvRoomSize = 1.0f / RoomSize;
	MinRoomX = (short)floor(worldMin.x * InvRoomSize);
	MaxRoomX = (short)ceil(worldMax.x * InvRoomSize);
	MinRoomZ = (short)floor(worldMin.z * InvRoomSize);
	MaxRoomZ = (short)ceil(worldMax.z * InvRoomSize);
	WorldMin.x = MinRoomX * RoomSize;
	WorldMax.x = MaxRoomX * RoomSize;
	WorldMin.z = MinRoomZ * RoomSize;
	WorldMax.z = MaxRoomZ * RoomSize;
	WorldMin.y = worldMin.y;
	WorldMax.y = worldMax.y;
	if (WorldMax.y < WorldMin.y)
		Warningf("phLevelSimple:InitRooms - WorldMax.y < WorldMin.y.  No problem, only x and z are used for phLevelSimple");
}

// 0x00587EB0
void phLevelSimple::NotifyInstChange(int levelIndex)
{
	switch (States[levelIndex]) {
	case STATE_ACTIVE:
	case STATE_ASLEEP: {
		phLevelCollider *collider = &Active[Indices[levelIndex]];
		collider->InactiveInst->Inst = collider->Collider->Inst;
		collider->Collider->Inst->LevelIndex = levelIndex;
		UpdateRoomOverhang(collider->Collider->Inst->Archetype->Bound->GetOverhang());
		break;
	}
	case STATE_INACTIVE:
	case STATE_FIXED:
	case STATE_STATIC:
		Warningf("phLevelSimple:NotifyInstChange - no-op on non-colliders");
		break;
	}
}

// 0x00587F50
int phLevelSimple::GetNextActive()
{
	if (ActiveCursor == 0xffff)
		ActiveCursor = 0;
	else
		ActiveCursor++;
	if (ActiveCursor >= NumMoving)
		return 0xffff;
	while (Active[Moving[ActiveCursor]].Room < EVERYWHERE_ROOM) {
		ClearMoved(Moving[ActiveCursor]);
		NumMoving--;
		if (ActiveCursor == NumMoving)
			return 0xffff;
		Moving[ActiveCursor] = Moving[NumMoving];
	}
	if (IsUpdating) {
		int index = Moving[ActiveCursor];
		if (States[Active[index].Collider->LevelIndex] != STATE_ACTIVE)
			return GetNextActive();
		return index;
	}
	return Moving[ActiveCursor];
}

// 0x005880F0
bool phLevelSimple::FUN_005880f0(const Vector3 &center, float radius, const phInst *inst, const Matrix34 &matrix, int includeFlags) const
{
	const phArchetype *archetype = inst->Archetype;
	if ((includeFlags & archetype->TypeFlags) && (archetype->IncludeFlags & 2)) {
		const phBound *bound = archetype->Bound;
		Vector3 position;
		bound->GetWorldOffset(matrix, position);
		float x = center.x - position.x;
		float y = center.y - position.y;
		float z = center.z - position.z;
		float distance = bound->GetRadius() + radius;
		if (x * x + y * y + z * z < distance * distance)
			return true;
	}
	return false;
}

// 0x00588180
bool phLevelSimple::FUN_00588180(const Vector3 &center, float radius, const phInst *inst, const Matrix34 &matrix, int includeFlags) const
{
	const phArchetype *archetype = inst->Archetype;
	if ((includeFlags & archetype->TypeFlags) && (archetype->IncludeFlags & 2)) {
		const phBound *bound = archetype->Bound;
		Vector3 position;
		bound->GetWorldOffset(matrix, position);
		float x = center.x - position.x;
		float z = center.z - position.z;
		float distance = bound->GetRadius() + radius;
		if (x * x + z * z < distance * distance)
			return true;
	}
	return false;
}

// 0x0058A190
bool phLevelSimple::ActivateAll()
{
	for (int i = EVERYWHERE_ROOM; i < NumRooms; i++) {
		phLevelInst *next;
		phLevelInst *inst;
		for (inst = Rooms[i].GetFirstStatic(Static); inst; inst = next) {
			next = inst->GetNext(Static);
			ActivateStatic(inst - Static);
		}
		// the original never moves on to the next one either
		inst = Rooms[i].GetFirstInactive(Inactive);
		while (inst)
			ActivateInactive(inst - Inactive);
	}
	return true;
}

// 0x0058D4A0
bool phLevelSimple::EnableObject(int levelIndex, int)
{
	switch (States[levelIndex]) {
	case STATE_ACTIVE: {
		phLevelCollider *collider = &Active[Indices[levelIndex]];
		DetachActive(collider);
		AttachActive(collider);
		break;
	}
	case STATE_ASLEEP: {
		phLevelCollider *collider = &Active[Indices[levelIndex]];
		DetachAsleep(collider);
		AttachActive(collider);
		break;
	}
	case STATE_INACTIVE: {
		phLevelInst *inst = &Inactive[Indices[levelIndex]];
		DetachInactive(inst);
		AttachInactive(inst);
		break;
	}
	case STATE_STATIC: {
		phLevelInst *inst = &Static[Indices[levelIndex]];
		inst->Inst->LevelIndex = ((phInstBreakable *)inst->Inst)->StartLevelIndex;
		DetachStatic(inst);
		AttachStatic(inst, false);
		break;
	}
	case STATE_FIXED: {
		phLevelInst *inst = &Fixed[Indices[levelIndex]];
		DetachFixed(inst);
		AttachFixed(inst);
		break;
	}
	}
	return true;
}

// 0x0058D5B0
void phLevelSimple::MoveActive(int levelIndex, const Matrix34 &matrix)
{
	if (levelIndex >= 0 && levelIndex < MaxObjects && (States[levelIndex] == STATE_ACTIVE || States[levelIndex] == STATE_ASLEEP)) {
		phLevelCollider *collider = &Active[Indices[levelIndex]];
		DetachActive(collider);
		collider->Collider->InertialCS->Reset();
		collider->Collider->Inst->Matrix = matrix;
		collider->Collider->Init(collider->Collider->Inst, collider->Collider->InertialCS, collider->Collider->Sleep);
		collider->Collider->Reset();
		if (collider->Collider->Sleep)
			collider->Collider->Sleep->Init(collider->Collider->InertialCS);
		AttachActive(collider);
	}
}

// 0x0058CFE0
int phLevelSimple::AddActiveObject(phInst *inst, bool staysAwake)
{
	phLevelCollider *collider = GetFreeActive();
	if (collider) {
		unsigned short levelIndex = GetFreeIndex();
		inst->LevelIndex = levelIndex;
		collider->Collider = &collider->OwnCollider;
		collider->Collider->LevelIndex = levelIndex;
		const phArchetype *archetype = inst->Archetype;
		phInertialCS *ics = &collider->OwnInertialCS;
		ics->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
		ics->Reset();
		phLevelInst *inactive = GetFreeInactive();
		inactive->Inst = inst;
		collider->InactiveInst = inactive;
		collider->Collider->Init(inactive->Inst, ics, &collider->OwnSleep);
		collider->OwnSleep.Init(ics);
		collider->StaysAwake = staysAwake;
		collider->Unknown07 = false;
		AttachActive(collider);
		collider->Collider->Inst->Activated(this);
		UpdateRoomOverhang(inst->Archetype->Bound->GetOverhang());
		return levelIndex;
	}
	Errorf("phLevelSimple:AddActiveObject(phInst) - ran out of active objects");
	inst->LevelIndex = phInst::NoLevelIndex;
	return phInst::NoLevelIndex;
}

// 0x0058D7D0
phCollider *phLevelSimple::ActivateInactive(int index)
{
	phLevelCollider *collider = GetFreeActive();
	if (collider) {
		phLevelInst *inst = &Inactive[index];
		DetachInactive(inst);
		collider->InactiveInst = inst;
		collider->Collider = &collider->OwnCollider;
		collider->Collider->LevelIndex = inst->Inst->LevelIndex;
		const phArchetype *archetype = inst->Inst->Archetype;
		phInertialCS *ics = &collider->OwnInertialCS;
		ics->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
		ics->Freeze();
		collider->Collider->Init(inst->Inst, ics, &collider->OwnSleep);
		collider->Collider->MaxMove = 0.0f;
		collider->Collider->IsSlow = true;
		collider->OwnSleep.Init(ics);
		collider->StaysAwake = false;
		collider->Unknown07 = false;
		AttachActive(collider);
		collider->Collider->Inst->Activated(this);
		return collider->Collider;
	}
	return 0;
}

// 0x0058D8C0
phCollider *phLevelSimple::ActivateStatic(int index)
{
	unsigned short levelIndex = GetFreeIndex();
	phLevelCollider *collider = GetFreeActive();
	if (collider) {
		phLevelInst *object = &Static[index];
		object->Inst->LevelIndex = levelIndex;
		DisableStatic(object);
		phLevelInst *inst = GetFreeInactive();
		inst->Inst = object->Inst;
		collider->InactiveInst = inst;
		collider->Collider = &collider->OwnCollider;
		collider->Collider->LevelIndex = levelIndex;
		const phArchetype *archetype = inst->Inst->Archetype;
		phInertialCS *ics = &collider->OwnInertialCS;
		ics->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
		ics->Freeze();
		collider->Collider->Init(inst->Inst, ics, &collider->OwnSleep);
		collider->Collider->MaxMove = 0.0f;
		collider->Collider->IsSlow = true;
		collider->OwnSleep.Init(ics);
		collider->StaysAwake = false;
		collider->Unknown07 = false;
		States[levelIndex] = STATE_ACTIVE;
		Indices[levelIndex] = collider - Active;
		AttachActive(collider);
		collider->Collider->Inst->Activated(this);
		return collider->Collider;
	}
	return 0;
}

// 0x0058E5A0
void phLevelSimple::DeleteObject(int levelIndex)
{
	FUN_00589eb0(levelIndex);
	phCollider *collider = 0;
	phInst *inst = 0;
	switch (States[levelIndex]) {
	case STATE_ACTIVE: {
		phLevelCollider *object = &Active[Indices[levelIndex]];
		collider = object->Collider;
		inst = collider->Inst;
		DetachActive(object);
		ReleaseActive(object);
		break;
	}
	case STATE_ASLEEP: {
		phLevelCollider *object = &Active[Indices[levelIndex]];
		collider = object->Collider;
		inst = collider->Inst;
		DetachAsleep(object);
		ReleaseActive(object);
		break;
	}
	case STATE_INACTIVE: {
		phLevelInst *object = &Inactive[Indices[levelIndex]];
		inst = object->Inst;
		DetachInactive(object);
		ReleaseInactive(object);
		break;
	}
	case STATE_STATIC: {
		phLevelInst *object = &Static[Indices[levelIndex]];
		inst = object->Inst;
		DetachStatic(object);
		ReleaseStatic(object);
		break;
	}
	case STATE_FIXED: {
		phLevelInst *object = &Fixed[Indices[levelIndex]];
		inst = object->Inst;
		DetachFixed(object);
		ReleaseFixed(object);
		break;
	}
	}
	Indices[levelIndex] = phInst::NoLevelIndex;
	States[levelIndex] = STATE_NONEXISTANT;
	if (collider)
		collider->LevelIndex = phInst::NoLevelIndex;
	if (inst) {
		if (inst->IsBreakable()) {
			phInstBreakable *breakable = (phInstBreakable *)inst;
			if (breakable->StartLevelIndex != phInst::NoLevelIndex)
				breakable->StartLevelIndex = phInst::NoLevelIndex;
		}
		inst->LevelIndex = phInst::NoLevelIndex;
	}
	ReleaseIndex(levelIndex);
}
