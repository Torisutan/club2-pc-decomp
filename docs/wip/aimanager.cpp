// 10 variants. aiCopMgr::GetLevel of src/mcai/manager.cpp. Only the order of the instructions for `direction` differs: retail loads start.x and start.z, then adds end.x and end.z.
// 0x004AA410
int aiCopMgr::GetLevel(const aiSighting *sighting)
{
	int index = aiRailNetwork::Get()->FindRail(sighting->Racer->GetPosition());
	if (index < 0)
		return 0;
	aiRail *rail = RAILNETWORK->GetRail(index);
	aiRoad *road = RAILNETWORK->GetRoad(rail->Road);
	float speed = sighting->Racer->GetVelocity().Mag();
	if (speed > SpeedLimit * MPH)
		return sighting->IsPlayer ? 4 : 3;

	if (speed > WrongWaySpeed * MPH)
		return sighting->IsPlayer ? 2 : 1;
	switch (road->FUN_00500580(sighting->Racer->GetPosition())) {
	case 1:
		return sighting->IsPlayer ? 2 : 1;
	case 2:
		return sighting->IsPlayer ? 2 : 1;
	}
	switch (road->Type) {
	case aiRoad::TYPE_RAILROAD:
		if (aiRailNetwork::Get()->FUN_004fa0f0(index, sighting->Racer->GetPosition()) < 10.0f)
			return sighting->IsPlayer ? 2 : 1;
		break;
	case aiRoad::TYPE_ROAD:
	case aiRoad::TYPE_FREEWAY:
		if (aiRailNetwork::Get()->FUN_004fa0f0(index, sighting->Racer->GetPosition()) < 10.0f) {
			const Vector3 &start = RAILNETWORK->GetNode(rail->StartNode)->Direction;
			const Vector3 &end = RAILNETWORK->GetNode(rail->EndNode)->Direction;
			Vector3 direction;
			direction.x = start.x + end.x;
			direction.z = start.z + end.z;
			const Vector3 &backward = sighting->Racer->GetObstacleMatrix().c;
			if (direction.x * backward.x + direction.z * backward.z > 0.0f)
				return sighting->IsPlayer ? 2 : 1;
		}
		break;
	}
	return 0;
}
