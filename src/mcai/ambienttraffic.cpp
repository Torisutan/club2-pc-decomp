// The file name is in the exe. aiAmbientTraffic, GetVehicleIndex, SetVehiclePosition, ChangeLanes, SetNextRail, ActivateVehicle and
// NetworkingPostQuit are in its messages; the other names are ours.
#include "mcai/ambienttraffic.h"

#include <float.h>
#include <math.h>

#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "mcai/ambientaudio.h"
#include "mcai/ambientvehicle.h"
#include "mcai/feedroadmanager.h"
#include "mcai/railnetwork.h"
#include "mcgame/netmgr.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/racebase.h"
#include "ph/collider.h"
#include "ph/level.h"
#include "ph/simulator.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"

void operator delete[](void *block);

inline float Square(float x)
{
	return x * x;
}

aiAmbientTraffic *TRAFFIC;                               // 0x0069947C
extern int InitialCreate;                                // 0x00662C24
extern int PerFrameCreate;                               // 0x00662C20
extern int Unknown00662C30;
extern float MinLaneChange2;                             // 0x00662C1C
extern int MaxPlaces;                                    // 0x00662C38, that FindPlace tries
extern int FadeStep;                                     // 0x00699484, for this frame

// 0x004E5A20
bool aiAmbientCreator::IsFull()
{
	return NumCreated >= MaxCreated;
}

// 0x004E5A40
void aiAmbientCreator::SetNumRoads(unsigned char count)
{
	NumRoads = count;
}

// 0x004E5A50
void aiAmbientCreator::Reset()
{
	NumPasses = 0;
	Unknown00 = 0;
	Unknown04 = 3;
	Unknown10 = -1;
	Unknown14 = -1;
	NumCreated = 0;
	MaxCreated = 60;
	MaxLaneChanges = 1;
	NumLaneChanges = 0;
	for (unsigned char i = 0; i < NumRoads; i++)
		Types[i] = -1;
}

// 0x004E5AA0
void aiAmbientCreator::SetType(unsigned char road, int type)
{
	Types[road] = type;
}

// 0x004E5AB0
void aiAmbientCreator::NextPass()
{
	Unknown00 = 0;
	NumPasses++;
}

// 0x004E5AC0
void aiRaceVehiclePool::ResetNext()
{
	Next = 0;
	Unknown04 = 0;
}

// 0x004E5AE0
void aiAmbientTraffic::Destroy()
{
	delete TRAFFIC;
	TRAFFIC = 0;
}

// 0x004E5B00
void aiAmbientTraffic::ClearCounts()
{
	for (int i = 0; i < NumDistances; i++)
		Counts[i] = 0;
}

// 0x004E5B20
void aiAmbientTraffic::NetworkingPostQuit(int peer)
{
	bool all = peer == 0;
	if (!all && !PLAYERMGR->IsValid(peer)) {
		Warningf("aiAmbientTraffic::NetworkingPostQuit - invalid player %d", peer);
		return;
	}
	for (int i = 0; i < NumVehicles; i++) {
		if (!Vehicles[i].Rail)
			continue;
		if (all) {
			Vehicles[i].ForgetPlayer(GetPlayer(peer));
		} else {
			for (int j = 0; j < PLAYERMGR->GetNumPlayers(); j++) {
				if (PLAYERMGR->IsValid(j))
					Vehicles[i].ForgetPlayer(GetPlayer(j));
			}
		}
	}
}

// 0x004E5C20
void aiAmbientTraffic::FileIO(datParser &parser)
{
	parser.AddValue("InitialCreate", &InitialCreate);
	parser.AddValue("PerFrameCreate", &PerFrameCreate);
}

// 0x004E5C60
bool aiAmbientTraffic::SetVehiclePosition(int index, const Vector3 &position)
{
	aiAmbientVehicle &vehicle = Vehicles[index];
	if (!vehicle.Rail) {
		Errorf("aiAmbientTraffic::SetVehiclePosition - vehicle %d not active", index);
		return false;
	}
	aiAmbientCollider *collider = vehicle.Collider;
	if (!collider) {
		if (vehicle.AcquireCollider()) {
			Warningf("aiAmbientTraffic::SetVehiclePosition - collider set for vehicle %d", index);
			collider = vehicle.Collider;
		} else {
			Errorf("aiAmbientTraffic::SetVehiclePosition - vehicle %d has no collider and none are available", index);
			return false;
		}
	}
	collider->OwnInertialCS.Matrix.d.Set(position);
	return true;
}

// 0x004E5D00
bool aiAmbientTraffic::ChangeLanes(int index, unsigned short fromRail, unsigned short toRail, float targetT)
{
	aiAmbientVehicle &vehicle = Vehicles[index];
	if (!vehicle.Rail) {
		Warningf("Tried to change lanes on an inactive vehicle");
		return false;
	}
	if (vehicle.Rail != RAILNETWORK->GetRail(fromRail)) {
		Warningf("aiAmbientTraffic::ChangeLanes() - fromRail doesn't match");
		return false;
	}
	vehicle.SetRail(toRail, targetT);
	vehicle.LaneChange = 2;
	return true;
}

// 0x004E5D80
bool aiAmbientTraffic::ChangeLanes(aiAmbientVehicle *vehicle, unsigned short rail, float part)
{
	vehicle->SetRail(rail, part);
	vehicle->LaneChange = 2;
	Creator.NumLaneChanges++;
	return true;
}

// 0x004E5DB0
bool aiAmbientTraffic::SetNextRail(int index, unsigned short rail, unsigned short nextRail)
{
	aiAmbientVehicle &vehicle = Vehicles[index];
	if (!vehicle.Rail) {
		Warningf("Tried to change lanes on inactive vehicle %d", index);
		return false;
	}
	if (vehicle.Rail != RAILNETWORK->GetRail(rail)) {
		Warningf("aiAmbientTraffic::SetNextRail() - currentRail for vehicle %d doesn't match", index);
		return false;
	}
	vehicle.NextRail = RAILNETWORK->GetRail(nextRail);
	return true;
}

// 0x004E5E30
int aiAmbientTraffic::GetVehicleIndex(const aiAmbientVehicle *vehicle)
{
	if (vehicle && vehicle >= Vehicles && vehicle <= &Vehicles[NumVehicles - 1])
		return ((unsigned int)vehicle - (unsigned int)Vehicles) / sizeof(aiAmbientVehicle);
	Warningf("Called GetVehicleIndex() on controlled vehicle?");
	return -1;
}

// 0x004E5F00
int aiAmbientTraffic::GetPlayerDistanceClass(const Vector3 &position)
{
	float nearest = FLT_MAX;
	Vector2 place(position.x, position.z);
	FeedRoadManager *roads = RAILNETWORK->FeedRoads;
	int count = roads->NumPlayers;
	for (int i = 0; i < count; i++) {
		float dist2 = roads->GetView(i)->Position.Dist2(place);
		if (dist2 < nearest)
			nearest = dist2;
	}
	if (nearest < PlayerDistances[0])
		return 0;
	if (nearest < PlayerDistances[1])
		return 1;
	if (nearest < PlayerDistances[2])
		return 2;
	return 3;
}

// 0x004E6350
bool aiAmbientTraffic::Deactivate(aiAmbientVehicle *vehicle)
{
	if (!vehicle->Rail) {
		Warningf("Tried to deactivate an inactive vehicle");
		return false;
	}
	vehicle->Deactivate();
	return true;
}

// 0x004E6380
bool aiAmbientTraffic::FadeIn(unsigned char &alpha)
{
	int value = alpha + FadeStep;
	alpha = value;
	return value > 255;
}

// 0x004E63A0
void aiAmbientTraffic::BreakLoose(aiAmbientVehicle *vehicle)
{
	if (PHLEVEL->States[vehicle->LevelIndex] == phLevel::STATE_STATIC)
		PHSIM->TryToBreak(vehicle, 0, 1e12f);
}

// 0x004E63D0
void aiAmbientTraffic::FUN_004e63d0(int unknown)
{
	Unknown00662C30 = unknown;
	RAILNETWORK->FUN_004fa7e0(unknown);
}

// 0x004E63F0
void aiAmbientTraffic::FUN_004e63f0(float scale)
{
	ViewDistances[0] = Square(scale * 50.0f);
	ViewDistances[1] = Square(scale * 200.0f);
	ViewDistances[2] = Square(scale * 300.0f);
}

// 0x004E64B0
aiAmbientVehicle *aiAmbientVehicleList::Find(aiAmbientVehicle *vehicle)
{
	if (vehicle) {
		int index = -1;
		for (int i = 0; i < Vehicles.GetCount(); i++) {
			if (Vehicles[i] == vehicle) {
				index = i;
				break;
			}
		}
		if (index >= 0)
			return Vehicles[index];
	} else if (Vehicles.GetCount() > 0) {
		return Vehicles.Last();
	}
	return 0;
}

// 0x004E6500
aiAmbientCreator::aiAmbientCreator()
{
	NumRoads = MaxRoads;
	Reset();
}

// 0x004E6510
aiAmbientVehicleType *aiRaceVehiclePool::GetType(int index)
{
	return (*Types)[index];
}

// 0x004E6520
aiAmbientVehicleType *aiAmbientTraffic::GetType(int index)
{
	return Types[index];
}

// 0x004E6530
int aiAmbientTraffic::GetNumTypes()
{
	return Types.GetCount();
}

// 0x004E6540
void aiAmbientTraffic::FUN_004e6540()
{
	AMBIENTAUDIO->Reset();
	for (int i = 0; i < Types.GetCount(); i++) {
		bool unused = Types[i]->Loaded && !(Types[i]->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Vehicles.GetSize() > 0)
			&& Types[i]->Lists[aiAmbientVehicleType::LIST_RACE].Vehicles.GetSize() > 0;
		if (unused)
			Types[i]->Release();
		Types[i]->Lists[aiAmbientVehicleType::LIST_RACE].Vehicles.Clear();
	}
	Displayf("Finished Releasing Race Layer Ambient Vehicle Pool");
}

// 0x004E6680
void aiAmbientTraffic::DestroyTypes()
{
	for (int i = 0; i < Types.GetCount(); i++) {
		delete Types[i];
		Types[i] = 0;
	}
	Types.Clear();
}

// 0x004E6850
bool aiAmbientTraffic::FindPlace(unsigned short railIndex, float &part, const aiAmbientVehicleType *type, bool hidden)
{
	FeedRoadManager *roads = RAILNETWORK->FeedRoads;
	int numPlayers = roads->NumPlayers;
	float last = 0.9f;
	float first = 0.1f;
	aiRail *rail = RAILNETWORK->GetRail(railIndex);
	bool allInside = false;
	int numInside = 0;
	int i, j;
	if (hidden) {
		Vector3 points[3];
		RAILNETWORK->GetFlatPosition(rail, 0.0f, points[0]);
		RAILNETWORK->GetFlatPosition(rail, 1.0f, points[1]);
		RAILNETWORK->GetFlatPosition(rail, 0.5f, points[2]);
		for (i = 0; i < 3; i++) {
			Vector2 place(points[i].x, points[i].z);
			bool outside = true;
			for (j = 0; j < numPlayers; j++) {
				if (!roads->GetView(j)->IsOutside(0, place)) {
					outside = false;
					break;
				}
			}
			if (outside) {
				for (j = 0; j < numPlayers; j++) {
					if (roads->GetView(j)->Virtual14(2, place)) {
						numInside++;
						if (i == 2 && numInside == 0) {
							first = 0.25f;
							last = 0.75f;
						}
					} else if (i == 0) {
						first = 0.5f;
					} else if (i == 1) {
						last = 0.5f;
					}
				}
			}
		}
		if (numInside == 0)
			return false;
		if (numPlayers * 3 == numInside && !(rail->Flags & aiRail::FLAG_80))
			allInside = true;
	}

	int count = Min(MaxPlaces, (int)(rail->Length / Spacing * 0.1f + 1.0f));
	float step = (last - first) / count;
	part = Max(Random.frand(), first);
	Creator.NumCreated++;
	for (i = 0; i < count; i++) {
		part += step;
		if (part > last)
			part = first;
		Vector3 position;
		RAILNETWORK->GetFlatPosition(rail, part, position);
		if (hidden && !allInside) {
			Vector2 place(position.x, position.z);
			bool outside = true;
			for (j = 0; j < numPlayers; j++) {
				if (!roads->GetView(j)->IsOutside(0, place)) {
					outside = false;
					break;
				}
			}
			if (outside) {
				for (j = 0; j < numPlayers; j++) {
					Vector2 place(position.x, position.z);
					if (roads->GetView(j)->Virtual14(2, place) && IsFree(rail, part, type))
						return true;
				}
			}
		} else if (IsFree(rail, part, type)) {
			return true;
		}
	}
	return false;
}

// 0x004E6BA0
void aiAmbientTraffic::UpdateRaceVehicles(aiRaceVehiclePool &pool, atArray<aiRaceVehicle> &vehicles)
{
	int count = vehicles.GetCount();
	for (int i = 0; i < count; i++)
		vehicles[i].Update();
}

// 0x004E6BD0
int aiAmbientTraffic::ActivateVehicle(int index, int type, unsigned short rail, float position, int variant)
{
	aiAmbientVehicle *wanted = index >= 0 ? &Vehicles[index] : 0;
	aiAmbientVehicle *vehicle = GetType(type)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Find(wanted);
	if (vehicle) {
		if (vehicle->GetIndex() == -1)
			Quitf("You tried to get an ambient vehilce which belongs to a Controlled pool");
		if (vehicle->Activate(rail, position, variant))
			return vehicle->GetIndex();
	} else {
		Warningf("aiAmbientTraffic::ActivateVehicle() - no available ambient vehicle with index %d of type %d", index, type);
	}
	return -1;
}

// 0x004E7110
void aiAmbientTraffic::TryToChangeLanes(aiAmbientVehicle *vehicles, int index, const Vector3 &direction, unsigned short rail, float angle, float part)
{
	float halfWidth = vehicles[index].Rail->Width * 0.05f;
	aiAmbientVehicle &vehicle = vehicles[index];
	Vector3 position = vehicle.Position;
	Vector3 right = direction;
	right.RotateY(angle);
	position.AddScaled(right, vehicle.Rail->Width * 0.1f);
	if (FindObstacle(&vehicle, position, position, direction, 25.0f, halfWidth))
		return;
	Vector3 start, end;
	RAILNETWORK->GetPosition(RAILNETWORK->GetRail(rail), part, start);
	RAILNETWORK->GetPosition(RAILNETWORK->GetRail(rail), 1.0f, end);
	if (start.Dist2(end) < MinLaneChange2)
		return;
	if (NETMGR->GetMyIndex() >= 0)
		NETMGR->SendAmbientChangeLanes(index, RAILNETWORK->GetIndex(vehicle.Rail), rail, part);
	ChangeLanes(&vehicle, rail, part);
}

// 0x004E72C0
bool aiAmbientTraffic::Deactivate(int index)
{
	return Deactivate(&Vehicles[index]);
}

// 0x004E72E0
void aiAmbientTraffic::FUN_004e72e0()
{
	FUN_004e63f0(1.0f);
}

// 0x004E7480
void aiAmbientCreator::ChooseTypes(aiAmbientTraffic *traffic)
{
	for (unsigned char i = 0; i < NumRoads; i++)
		SetType(i, traffic->ChooseType(i, traffic->GetNumTypes()));
}
