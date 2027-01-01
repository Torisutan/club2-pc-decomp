// Functions of ambienttraffic.cpp that are not exact yet.
#include "../../src/mcai/ambienttraffic.cpp"

#include "data/timemgr.h"
#include "gfx/rstate.h"
#include "mcgame/car.h"
#include "vehicle/gyro.h"
#include "vehicle/sim.h"

extern float Unknown00662C14;                            // how far a change of lanes takes it, for its speed
extern bool Unknown00662C34;                             // true: takes the roads in their order, not by chance
extern int Unknown00662C3C;
// Our names.
extern float MaxWayDistance;                             // 0x00662C00, behind the player, negative
extern float MinWayDistance;                             // 0x00662C04
extern float MaxWayDot;                                  // 0x00662C08
extern float MaxWaySkill;                                // 0x00662C0C
extern float MaxHeightDifference;                        // 0x00662C10
extern float MinGap;                                     // 0x00662C2C

// For Update.
inline aiAmbientVehicle *aiRaceVehiclePool::GetVehicles()
{
	return GetCount() ? &(*Vehicles)[0] : 0;
}

// 10 variants. Retail keeps the x difference in memory and only z on the x87 stack.
// 0x004E5E90
int aiAmbientTraffic::GetDistanceClass(const Vector3 &position)
{
	float dist2 = Square(gfxRenderState::GetCamera().d.x - position.x) + Square(gfxRenderState::GetCamera().d.z - position.z);
	if (dist2 < ViewDistances[0])
		return 0;
	if (dist2 < ViewDistances[1])
		return 1;
	if (dist2 < ViewDistances[2])
		return 2;
	return 3;
}

// 9 variants. Only the operand order of one lea (edx + esi for esi + edx) differs.
// 0x004E65C0
void aiAmbientTraffic::LoadRaceTypes(mcRaceBase *race)
{
	Displayf("Started Loading Race Specific Ambient Types ..");
	int numAmbients = race->ControlledAmbients.GetCount();
	short counts[40] = { 0 };
	int i;
	for (i = 0; i < numAmbients; i++)
		counts[Table.Find(race->ControlledAmbients[i].Model)]++;
	for (i = 0; i < Types.GetCount(); i++) {
		short count = counts[i];
		if (count > 0) {
			Types[i]->Lists[aiAmbientVehicleType::LIST_RACE].Vehicles.Resize(count);
			if (!Types[i]->Loaded)
				Types[i]->Load(count);
		}
	}
	Displayf("Finished Loading Race Specific Ambient Types ..");
}

// 10 variants. Retail does weight - share with fxch, fsub, fxch, fstp: the share is still alive on the x87 stack.
// 0x004E6760
int aiAmbientTraffic::ChooseType(unsigned char road, int numTypes)
{
	float best = -FLT_MAX;
	int found = -1;
	for (int i = 0; i < numTypes; i++) {
		float weight = Table.GetWeight(road, i);
		if (weight > 0.0f) {
			float share = 0.0f;
			atArray<aiAmbientVehicle *> &vehicles = GetType(i)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Vehicles;
			if (NumActive > 0)
				share = (float)(vehicles.GetSize() - vehicles.GetCount()) / NumActive;
			weight = weight - share;
			if (weight > best && GetType(i)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].Vehicles.GetSize() > 0) {
				best = weight;
				found = i;
			}
		}
	}
	if (found != -1 && GetType(found)->Lists[aiAmbientVehicleType::LIST_TRAFFIC].GetLast())
		return found;
	return -1;
}

// 10 variants. Only the operand order of the z product differs.
// 0x004E6C70
void aiAmbientTraffic::MakeWay(aiAmbientVehicle *vehicle, const Vector3 &position, const Vector3 &direction)
{
	Vector3 offset;
	offset.Subtract(position, vehicle->GetObstacleMatrix().d);
	Vector3 right = direction;
	right.RotateY(-PI / 2.0f);
	float side = right.Dot(offset);
	BreakLoose(vehicle);
	float limit = 1.0f;
	if (!(RAILNETWORK->Flags & aiRailNetwork::FLAG_LEFT_LANES))
		limit = -1.0f;
	if (side > limit)
		vehicle->Side = -1;
	else
		vehicle->Side = 1;
}

// Not exact after 10 variants (this form not tried in it, but it solved the same spot in MakeWayForPlayer: `fabs(...) < MaxHeightDifference`):
// retail loads MaxHeightDifference after the height and compares with fcompp, ours compares with
// memory.
// 0x004E6220
aiObstacle *aiAmbientTraffic::FindObstacle(aiAmbientVehicle *vehicle, const Vector3 &position, const Vector3 &start,
	const Vector3 &direction, float distance, float width)
{
	if (vehicle->Collider)
		return 0;
	aiObstacle *lists[9];
	aiObstacleGrid *grid = RAILNETWORK->Obstacles;
	grid->GetNeighbors(grid->GetCell(position), lists);
	for (int i = 0; i < 9; i++) {
		for (aiObstacle *obstacle = lists[i]; obstacle; obstacle = obstacle->Next) {
			if (obstacle != vehicle && MaxHeightDifference > fabsf(obstacle->GetObstacleMatrix().d.y - position.y)
				&& position.Dist2(obstacle->GetObstacleMatrix().d) < distance * distance
				&& FUN_00611450(start, direction, obstacle->GetObstacleMatrix().d) < width * width)
				return obstacle;
		}
	}
	return 0;
}

// Not exact after 10 variants: retail runs into the loop over t without padding, ours jumps over 14 bytes of it; the registers for
// RAILNETWORK in the loop are then one further.
// 0x004E6D40
void aiAmbientTraffic::MakeWayForPlayer()
{
	mcPlayer *player = GetPlayer(0);
	if (player->Car->Gyro->RollSign)
		return;
	if (player->GetVelocity().Mag2() < Square(10.0f * MPH))
		return;
	const Vector3 &position = player->GetMatrix().d;
	Vector3 start, end, point, direction;
	start.Scale(player->GetMatrix().c, -MinWayDistance);
	start.Add(position);
	end.Scale(player->GetMatrix().c, -MaxWayDistance);
	end.Add(position);
	direction.Scale(player->GetMatrix().c, -MinWayDistance);
	unsigned short lastCell = 0xffff;
	for (float t = 0.0f; t < 1.0f; t += 0.1f) {
		point.Lerp(t, end, start);
		unsigned short cell = RAILNETWORK->Obstacles->GetCell(point);
		if (cell != lastCell && cell != 0xffff) {
			for (aiObstacle *obstacle = RAILNETWORK->Obstacles->GetFirst(cell); obstacle; obstacle = obstacle->Next) {
				if (obstacle->Virtual14() != aiAmbientVehicle::OBSTACLE_TYPE)
					continue;
				aiAmbientVehicle *vehicle = (aiAmbientVehicle *)obstacle;
				if (vehicle->List != aiAmbientVehicleType::LIST_TRAFFIC)
					continue;
				int kind = vehicle->Type->Kind;
				if ((kind == 0 || kind == 2 || kind == 3) && kind != 6 && vehicle->Speed > 10.0f * MPH && vehicle->Skill < MaxWaySkill
					&& fabs(vehicle->GetObstacleMatrix().d.y - position.y) < MaxHeightDifference) {
					float dot = player->GetMatrix().c.Dot(vehicle->GetObstacleMatrix().c);
					if (dot < MaxWayDot && dot > -1.0f) {
						float dist2 = position.Dist2(vehicle->GetObstacleMatrix().d);
						if (dist2 > MaxWayDistance * MaxWayDistance && dist2 < MinWayDistance * MinWayDistance) {
							float lineDist2 = FUN_00611450(position, direction, vehicle->GetObstacleMatrix().d);
							float width = 3.0f;
							if (vehicle->Rail)
								width = vehicle->Rail->Width * 0.05f;
							if (lineDist2 < width * width && !vehicle->Collider) {
								Vector3 back;
								back.Negate(vehicle->Matrix.c);
								MakeWay(vehicle, position, back);
							}
						}
					}
				}
			}
		}
		lastCell = cell;
	}
}

// Not exact after 9 variants: retail keeps the differences of the distance on the x87 stack, and stores the distance and
// type->Radius before it calls GetRadius; ours takes the root after the call. FUN_00610240 is not matched yet either.
// 0x004E5FE0
bool aiAmbientTraffic::IsFree(const aiRail *rail, float part, const aiAmbientVehicleType *type)
{
	Vector3 position, direction;
	RAILNETWORK->GetPosition(rail, part, position);
	RAILNETWORK->GetDirection(rail, part, direction);
	direction.Normalize();
	float distance;
	aiObstacle *lists[9];
	unsigned short cell = RAILNETWORK->Obstacles->GetCell(position);
	RAILNETWORK->Obstacles->GetNeighbors(cell, lists);
	for (int i = 0; i < 9; i++) {
		for (aiObstacle *obstacle = lists[i]; obstacle; obstacle = obstacle->Next) {
			if (obstacle->Virtual14() == aiAmbientVehicle::OBSTACLE_TYPE) {
				aiAmbientVehicle *vehicle = (aiAmbientVehicle *)obstacle;
				if (vehicle->Rail == rail) {
					distance = (vehicle->RailPart - part) / vehicle->InvRailLength;
					if (vehicle->GetRadius() + type->Radius + MinGap > distance)
						return false;
				} else if (vehicle->NextRail == rail) {
					distance = sqrtf(position.Dist2(vehicle->GetObstacleMatrix().d));
					if (vehicle->GetRadius() + type->Radius + MinGap > distance)
						return false;
				} else {
					Vector2 size;
					vehicle->GetSize(size);
					Vector2 halfSize = type->HalfSize;
					if (FUN_00610240(position, direction, halfSize.y + MinGap, halfSize.x, vehicle->GetObstacleMatrix().d,
						vehicle->GetObstacleMatrix().c, size.y, size.x))
						return false;
				}
			} else {
				Vector2 size;
				float radius = obstacle->GetSize(size);
				distance = sqrtf(position.Dist2(obstacle->GetObstacleMatrix().d));
				if (type->Radius + radius + MinGap > distance)
					return false;
			}
		}
	}
	return true;
}

// 10 variants. Retail keeps index in memory and computes the capacity before it tests the flags.
// 0x004E76C0
bool aiAmbientTraffic::CreateVehicle(int type, unsigned short road, bool hidden)
{
	const aiAmbientVehicleType *vehicleType = GetType(type);
	float length = vehicleType->HalfSize.y;
	const aiRoad *place = RAILNETWORK->GetRoad(road);
	if (place->Capacity - place->Occupied < length * 2.0f)
		return false;
	int numRails = place->NumRails;
	int i = 0;
	int index;
	if (Creator.LastRail != -1) {
		index = Creator.LastRail;
		i = numRails - Creator.NumRailsLeft;
		Creator.NumRailsLeft = -1;
		Creator.LastRail = -1;
	} else {
		index = Random.irand(0, numRails);
	}
	for (; i < numRails && !Creator.IsFull(); i++) {
		index++;
		if (index >= numRails)
			index = 0;
		unsigned short number = place->Rails[index];
		const aiRail *rail = RAILNETWORK->GetRail(number);
		float capacity = rail->Length * place->TrafficDensity * 0.1f;
		if (!(rail->Flags & (aiRail::FLAG_4 | aiRail::FLAG_SIDEWALK | aiRail::FLAG_MERGE)) && capacity > rail->Occupied.Get()) {
			float part = 0.0f;
			if (FindPlace(number, part, vehicleType, hidden)) {
				int variant = Random.irand(256);
				int vehicle = ActivateVehicle(-1, type, number, part, variant);
				if (vehicle >= 0) {
					if (NETMGR->GetMyIndex() >= 0)
						NETMGR->SendAmbientActivate(vehicle, type, variant, number, part);
					return true;
				}
			}
		}
	}
	if (road > Creator.NextRoad && i < numRails && Creator.IsFull()) {
		Creator.NumRailsLeft = numRails - i;
		Creator.LastRail = index;
	}
	return false;
}

// 10 variants. Only the start differs: retail has the address of the node before it adds the 50.
// 0x004E7910
void aiAmbientTraffic::ChangeSomeLanes(aiAmbientVehicle *vehicles, int count, int first, int step, aiAmbientCreator &creator)
{
	int last = first + step;
	if (last > count)
		last = count;
	creator.NumLaneChanges = 0;
	for (int i = first; i < last; i++) {
		if (creator.NumLaneChanges >= creator.MaxLaneChanges)
			return;
		aiAmbientVehicle &vehicle = vehicles[i];
		const aiRail *rail = vehicle.Rail;
		if (!rail || vehicle.Distance > 1 || rail->Flags & aiRail::FLAG_MERGE)
			continue;
		float distance = vehicle.Type->FrontLength + 50.0f;
		Vector3 ahead = vehicle.Position;
		Vector3 start;
		start = vehicle.Matrix.d;
		const aiRailNode *node = RAILNETWORK->GetNode(rail->EndNode);
		Vector3 end = node->Position;
		Vector3 direction;
		direction.Subtract(end, start);
		direction.Normalize();
		ahead.AddScaled(direction, distance);
		float width = rail->Width * 0.05f;
		aiObstacle *obstacle = FindObstacle(&vehicle, ahead, start, direction, distance, width);
		if (vehicle.LaneChange)
			continue;
		const aiRoad *road = RAILNETWORK->GetRoad(rail->Road);
		if (road->Type != aiRoad::TYPE_ROAD && road->Type != aiRoad::TYPE_FREEWAY)
			continue;
		if (rail->Flags & aiRail::FLAG_CURVE || vehicle.RailPart < 0.05f)
			continue;
		bool left = rail->Left != 0xffff && !(RAILNETWORK->GetRail(rail->Left)->Flags & aiRail::FLAG_MERGE);
		bool right = rail->Right != 0xffff && !(RAILNETWORK->GetRail(rail->Right)->Flags & aiRail::FLAG_MERGE);
		if (!left && !right)
			continue;
		float margin = Random.frand(20.0f, 30.0f);
		float speed = vehicle.Speed;
		float room = vehicle.GetSpeedCoeff() * speed;
		float part = (room * Unknown00662C14 + margin) * vehicle.InvRailLength + vehicle.RailPart;
		if (part >= 1.0f)
			continue;
		if (!obstacle || obstacle->Virtual14() == 0 || obstacle->Virtual14() == 1)
			continue;
		const Vector3 &velocity = vehicle.GetVelocity();
		const Vector3 &obstacleVelocity = obstacle->GetVelocity();
		if (velocity.Dot(obstacleVelocity) > 0.0f && obstacle->GetVelocity().Mag() > vehicle.GetVelocity().Mag())
			continue;
		if (!vehicle.LaneChange && left)
			TryToChangeLanes(vehicles, i, direction, rail->Left, PI / 2, part);
		if (!vehicle.LaneChange && right)
			TryToChangeLanes(vehicles, i, direction, rail->Right, -PI / 2, part);
	}
}

// 8 variants. Retail compares NumVehicles with 0 before the two stores above the loop.
// 0x004E7DC0
void aiAmbientTraffic::Reset()
{
	aiAmbientVehicle::FUN_004ec410();
	Creator.Reset();
	if (CurrentRace.AmbientDensity && CurrentRace.Unknown162) {
		int i;
		Unknown118 = 0;
		FadeStep = 0;
		for (i = 0; i < NumVehicles; i++)
			Vehicles[i].LeaveTraffic();
		for (i = 0; i < GetNumTypes(); i++)
			GetType(i)->SortLists();
		aiAmbientCollider::ResetAll();
		aiAmbientVehicle::ResetEffects();
		NumToCreate = InitialCreate;
		NextLaneChange = 0;
		Unknown114 = 0;
		Creator.Reset();
		ChooseTypes();
		Frame = 0;
		NumActive = 0;
		Unknown80 = 2;
		Unknown81 = 0;
		MergeMgr->Reset();
		Unknown84 = 0;
		Unknown88 = 15;
	}
	int count = RaceVehicles.GetCount();
	for (int i = 0; i < count; i++)
		RaceVehicles[i].Reset();
	RacePool.ResetNext();
	NumActive = 0;
	AMBIENTAUDIO->Reset();
	ClearCounts();
	Unknown8F = false;
	NextFar = 0;
	FarSeconds = 0.0f;
	Unknown8D = true;
	Unknown8E = true;
	FUN_004e72e0();
}

// 10 variants. Retail has the 0 in ebp, not in ebx, and the slots of roads and done are swapped.
// 0x004E8140
void aiAmbientTraffic::CreateVehicles(int count, bool isFirst)
{
	FeedRoadManager *roads = RAILNETWORK->FeedRoads;
	if (isFirst)
		roads->FindAll();
	if (!roads->HasRoads())
		return;
	if (count == 0 || NETMGR->IsActive() && NETMGR->GetMyIndex() != 0)
		return;
	int done = 0;                                        // the vehicles, or the roads that it tried
	if (Unknown00662C34) {
		int numRoads = roads->Roads[0].GetCount();
		int limit = Creator.NextRoad + Creator.RoadsPerFrame + 1;
		bool isUsable[10] = { true, true, true, true, true, true, true, true, true, true };
		Creator.NumCreated = 0;
		int last = numRoads < limit ? numRoads : limit;
		int i;
		int k = 0;
		for (i = Creator.NextRoad; i < last && done < count; i++, k++) {
			if (isUsable[k]) {
				unsigned short number = roads->Roads[0][i];
				isUsable[k] = false;
				const aiRoad *road = RAILNETWORK->GetRoad(number);
				int type = ChooseType(road, GetNumTypes());
				if (type != -1 && CreateVehicle(type, number, !isFirst)) {
					unsigned char hood = road->Hood;
					Creator.SetType(hood, ChooseType(road, GetNumTypes()));
					done++;
					isUsable[k] = true;
				}
				if (Creator.IsFull() && done < count)
					break;
			}
		}
		if (i > Creator.NextRoad)
			Creator.NextRoad = i;
		if (roads->IsPassDone()) {
			if (numRoads == Creator.NextRoad)
				Creator.NextPass();
			if (Creator.NumPasses >= 1) {
				Creator.NumPasses = 0;
				Creator.NextPass();
				roads->NextPass();
			}
		}
	} else {
		int made = 0;
		for (; done < 4; done++) {
			if (made >= count)
				return;
			const aiRoad *road = RAILNETWORK->GetRoad(roads->GetRoad());
			unsigned char hood = road->Hood;
			int type = ChooseType(road, GetNumTypes());
			if (type != -1) {
				int numRoads = roads->Roads[0].GetCount();
				int index = Random.irand(0, numRoads);
				for (int i = 0; i < numRoads; i++) {
					index++;
					if (index >= numRoads)
						index = 0;
					unsigned short number = roads->Roads[0][index];
					if (RAILNETWORK->GetRoad(number)->Hood == hood && CreateVehicle(type, number, !isFirst)) {
						made++;
						break;
					}
				}
			}
		}
	}
}

// 10 variants. Retail has isRaining in al and numViews in ecx.
// 0x004E8500
void aiAmbientTraffic::Update()
{
	if (CurrentRace.Unknown159 && NETMGR->GetMyIndex() < 0)
		return;
	Frame++;
	NumActive = 0;
	Unknown84 = 0;
	ClearCounts();
	float seconds = datTimeManager::GetSeconds();
	UpdateAll(Vehicles, NumVehicles, NextLaneChange, Unknown118, Step, NextFar, MaxFar, seconds, FarSeconds);
	RAILNETWORK->FeedRoads->NumTested = Unknown84;

	int maxActive;
	bool isRaining = CurrentRace.Weather == 2;
	int numViews = CurrentRace.NumViews;
	if (CurrentRace.Unknown159)
		maxActive = isRaining ? MaxActive[3] : MaxActive[2];
	else
		maxActive = isRaining ? MaxActive[numViews] : MaxActive[numViews - 1];
	if (NumActive < maxActive) {
		Unknown8F = false;
		bool isMoving = false;
		int numPlayers = CurrentRace.NumPlayers;
		for (int i = 0; i < numPlayers; i++) {
			if (PLAYERMGR->IsValid(i) && GetPlayer(i)->Car->Sim->GetSpeed() > 0.5f) {
				isMoving = true;
				break;
			}
		}
		if (!isMoving && (Counts[0] > Unknown00662C3C || NumActive > 20))
			Unknown8F = true;
		if (Unknown8D && !Unknown8F)
			CreateVehicles(NumToCreate, NumToCreate == InitialCreate);
	}
	NumToCreate = PerFrameCreate;
	FadeStep = (int)(datTimeManager::GetSeconds() * 750.0f);

	UpdateRaceVehicles(RacePool, RaceVehicles);
	int next = 0;
	float farSeconds = seconds;
	UpdateAll(RacePool.GetVehicles(), RacePool.GetCount(), RacePool.Next, RacePool.Unknown04, RacePool.Step, next, RacePool.GetCount(),
		seconds, farSeconds);
	if (!Paused && NumVehicles) {
		AMBIENTAUDIO->Update();
		if (NETMGR->GetMyIndex() >= 0)
			NETMGR->SendAmbientEvents(true);
	}
}

// 2 variants. EXACT, but only with the last statement of the loop, which does nothing: probably a debug message that was compiled out.
// 0x004E74D0
bool aiAmbientTraffic::LoadTypes(const char *city)
{
	Table.Load(city, CurrentRace.GetTimeOfDayName());
	short count = Table.GetCount();
	if (count > 0) {
		Types.SetCount(count);
		for (int i = 0; i < GetNumTypes(); i++) {
#line 0x353
			Types[i] = NEW aiAmbientVehicleType;
			GetType(i)->Load(Table.GetEntry(i)->Name, Table.GetEntry(i)->Count);
			NumVehicles += Table.GetEntry(i)->Count;
			Table.GetEntry(i);
		}
	}
	if (count < 1) {
		Types.SetCount(1);
#line 0x365
		Types[0] = NEW aiAmbientVehicleType;
		GetType(0)->Load("va_accord_l", 300);
		NumVehicles = 300;
	}
	return true;
}
