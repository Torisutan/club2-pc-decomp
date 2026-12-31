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
				&& Dist2(position, obstacle->GetObstacleMatrix().d) < distance * distance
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
				int kind = vehicle->Type->Unknown1F8;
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
	RAILNETWORK->FUN_004fabf0(rail, part, direction);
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
					distance = sqrtf(Dist2(position, vehicle->GetObstacleMatrix().d));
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
				distance = sqrtf(Dist2(position, obstacle->GetObstacleMatrix().d));
				if (type->Radius + radius + MinGap > distance)
					return false;
			}
		}
	}
	return true;
}
