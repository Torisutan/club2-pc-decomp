#include "mcgame/car.h"
#include "core/new.h"
#include "core/output.h"
#include "fx/track.h"
#include "mcai/brain.h"
#include "mcai/manager.h"
#include "mcai/opponent.h"
#include "mceffects/swptx.h"
#include "mcgame/caraudio.h"
#include "mcgame/cardamage.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/pausemenu.h"
#include "mcgame/racebase.h"
#include "mcgame/racemgr.h"
#include "ph/archetype.h"
#include "ph/bound.h"
#include "ph/collider.h"
#include "ph/impact.h"
#include "ph/level.h"
#include "ph/material.h"
#include "vehicle/driver.h"
#include "vehicle/gyro.h"
#include "vehicle/manager.h"
#include "vehicle/stuck.h"
#include "vehicle/wheel.h"
#include "vehicle/wheelptx.h"

bool CarWeapons;                                         // 0x006993D8
bool InfiniteNitro;                                      // 0x006993D9

void operator delete[](void *block);

// 0x004D15B0
mcCar::mcCar()
{
	TrackCount = 0;
	Tracks = 0;
	WheelPtx = 0;
	Timer = 0;
	Pickups = 0;
	Player = 0;
	IsOpponent = false;
	Unknown7E = false;
	Removed = false;
}

// 0x004D1DD0
mcCar::~mcCar()
{
	delete[] Tracks;
	delete WheelPtx;
	delete Timer;
	delete Pickups;
	if (vehManager::GetInstance() && !Removed)
		vehManager::GetInstance()->Remove(this);
}

// 0x004D1600
void mcCar::Reset()
{
	vehAutoCar::Reset();
	if (Model)
		Model->Reset();
	if (Damage)
		Damage->Reset();
	if (Audio)
		Audio->Reset();
	for (int i = 0; i < TrackCount; i++)
		Tracks[i].Reset();
	if (WheelPtx)
		WheelPtx->Reset();
	if (Timer)
		Timer->Reset();
	if (Pickups)
		Pickups->Reset();
}

// 0x004D1680
void mcCar::UpdateTracks(lvlTrackManager &tracks, const vehWheel &wheel)
{
	lvlTrackType type = lvlTrackNone;
	if (wheel.Sliding && wheel.Material && wheel.Material->GetPtxIndex(0) != vehWheelPtx::RULE_SPLASH)
		type = lvlTrackTire;
	if (GetSim()->IsBike()) {
		if (wheel.Slip < 0.9f)
			type = lvlTrackNone;
		else
			tracks.SetWheelWidth(wheel.Width * 0.33f);
	} else {
		tracks.SetWheelWidth(wheel.Width);
	}
	Vector3 position(wheel.ContactMatrix.d);
	position.y += 0.1f;
	tracks.Update(position, wheel.ContactMatrix.b, type);
}

// 0x004D1C70
bool mcCar::Virtual18(phImpact *impact, phInst *other)
{
	if (other) {
		if (Flags == other->Flags) {
			impact->NumContacts = 0;
			return false;
		}
		if (other->Archetype->Bound->IsForceField() && Sim->GetICS()->Velocity.y > 10.0f) {
			impact->NumContacts = 0;
			return false;
		}
	}
	if (Input)
		Input->Impact(impact, other);
	if (Driver && GetSim()->Mode == vehCarSim::MODE_DRIVE)
		Driver->Virtual30(impact, other);
	if (Damage) {
		if (!Unknown7E || (impact->ColliderA && (impact->ColliderA->Inst->Archetype->TypeFlags & 0x800)) ||
			(impact->ColliderB && (impact->ColliderB->Inst->Archetype->TypeFlags & 0x800)))
			Damage->Virtual28(impact, other);
	}
	return false;
}

// 0x004D1D80
void mcCar::Remove()
{
	PHLEVEL->DeleteObject(LevelIndex);
	GetModel()->Hide();
	if (vehManager::GetInstance())
		vehManager::GetInstance()->Remove(this);
	Removed = true;
}
