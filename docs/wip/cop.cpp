// 9 variants: only the order in which Dist2 adds the squares differs.
// Looks at the roads that a road leads to, and at theirs, for the closest rail that is on the way of someone.
// 0x004B1A90
void aiCop::FindRespawnRail(int depth, const aiRoad *road, const Matrix34 &matrix, const Vector2 &position, const Vector2 &direction,
	float minCos, unsigned short *rail, float *distance, int *tries)
{
	for (int i = 0; i < road->NumNeighbors; i++) {
		aiRoad *neighbor = RAILNETWORK->GetRoad(road->Neighbors[i]);
		Vector2 way(neighbor->Center.x - position.x, neighbor->Center.y - position.y);
		float invLength = way.InvMag();
		way.Scale(invLength);
		float cos = -(way.x * direction.x + way.y * direction.y);
		if (minCos < 0.0f)
			cos = 1.0f;
		if (cos > minCos) {
			for (int j = 0; j < neighbor->NumRails; j++) {
				unsigned short index = neighbor->Rails[j];
				aiRail *next = RAILNETWORK->GetRail(index);
				if (!(next->Flags & aiRail::FLAG_IGNORE)) {
					if (--*tries <= 0)
						return;
					const Vector3 &start = RAILNETWORK->GetNode(next->StartNode)->Position;
					if (matrix.d.Dist2(start) > 300.0f * 300.0f && aiCopMgr::IsRespawnAllowed(start)) {
						float nextDistance = RAILNETWORK->Router->FindDistance(next, matrix.d) / cos;
						if (nextDistance < *distance) {
							*distance = nextDistance;
							*rail = index;
						}
					}
				}
			}
			if (depth)
				FindRespawnRail(depth - 1, neighbor, matrix, position, direction, minCos, rail, distance, tries);
			if (*tries <= 0)
				return;
		}
	}
}

// 9 variants: position.y is copied with mov, retail has fld and fstp; the registers after it differ because of that.
// 0x004B1F20
bool aiCop::Respawn()
{
	int index = 0;
	if (CurrentRace.NumPlayers > 1)
		index = irand() % CurrentRace.NumPlayers;
	mcPlayer *player = GetPlayer(index);
	const Vector3 &playerPosition = player->GetObstacleMatrix().d;
	if (!(playerPosition.Dist2(GetPosition()) < 300.0f * 300.0f) && aiCopMgr::IsRespawnAllowed(player->GetMatrix().d)) {
		const Vector3 &back = player->GetObstacleMatrix().c;
		Vector2 position(playerPosition.x, playerPosition.z);
		Vector2 direction(back.x, back.z);
		float speed = player->GetVelocity().Mag();
		float minCos;
		if (speed < 60.0f * MPH)
			minCos = -1.0f;
		else
			minCos = speed / sqrtf(speed * speed + (60.0f * MPH) * (60.0f * MPH));

		int playerRail = RAILNETWORK->FindRail(playerPosition);
		if (playerRail >= 0) {
			aiRail *lastRail = RAILNETWORK->GetRail(playerRail);
			aiRoad *road = RAILNETWORK->GetRoad(lastRail->Road);
			if (road->Type == aiRoad::TYPE_ROAD || road->Type == aiRoad::TYPE_FREEWAY) {
				int i;
				for (i = 0; i < road->NumRails; i++)
					if (!(RAILNETWORK->GetRail(road->Rails[i])->Flags & aiRail::FLAG_IGNORE))
						break;
				if (i != road->NumRails) {
					unsigned short rail = 0xffff;
					float distance = 500.0f;
					int tries = 100;
					FindRespawnRail(2, road, player->GetObstacleMatrix(), position, direction, minCos, &rail, &distance, &tries);
					if (rail != 0xffff) {
						aiRailNode *node = RAILNETWORK->GetNode(RAILNETWORK->GetRail(rail)->StartNode);
						Matrix34 matrix;
						matrix.Identity();
						matrix.d.Set(node->Position);
						matrix.RotateY(atan2f(node->Direction.x, node->Direction.z) + PI);
						Vector3 velocity = matrix.c * (-120.0f * MPH);
						Opponent->Car->Reset();
						Teleport(matrix, velocity);
						Pursuit.Racer = player;
						Mode = MODE_RESPAWNED;
						SetState(STATE_CHASE, 0);
						ModeTime = 0.0f;
						return true;
					}
				}
			}
		}
	}
	return false;
}

// 9 variants: retail has &Pursuit in edi and MODE_CHASE in ebp, ours the other way round, and other small changes that follow from it.
// 0x004B2240
void aiCop::UpdateState()
{
	if (Mode == MODE_RACE || Mode == MODE_SHORTCUT)
		return;
	Scan();
	if (!Pursuit.Racer) {
		if (Mode == MODE_PATROL) {
			if (RespawnCop && Respawn())
				return;
			for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
				mcPlayerManager *players = PLAYERMGR;
				if (players->GetPlayer(i)->GetMatrix().d.FlatDist(GetPosition()) < RemoveDistance)
					return;
			}
			Opponent->Reset();
		}
		return;
	}

	mcCar *car = aiCopMgr::GetCar(&Pursuit);
	bool wrecked = true;
	bool hidden = false;
	if (car && (car->GetSim()->Mode == vehCarSim::MODE_DRIVE || car->GetSim()->Mode == vehCarSim::MODE_WIPEOUT)) {
		wrecked = false;
		if (car->Pickups)
			hidden = car->Pickups->GetActivePowerup() == 4;
	}
	switch (Mode) {
	case MODE_WAIT:
	case MODE_PATROL:
	case MODE_PATROL_ROUTE:
		if (RespawnCop && Respawn())
			return;
		if (!wrecked) {
			float distance = Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition());
			if (distance > LoseDistance * 0.75f)
				Mode = MODE_SURPRISE;
			else
				Mode = MODE_CHASE;
			ChangeState(STATE_CHASE, 0);
			ModeTime = 0.0f;
		}
		break;
	case MODE_SURPRISE: {
		float distance = Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition());
		if (wrecked || hidden || distance > SurpriseLoseDistance || ModeTime > SurpriseLoseTime) {
			StartPatrol();
		} else if (distance < LoseDistance * 0.5f) {
			Mode = MODE_CHASE;
			ModeTime = 0.0f;
		}
		break;
	}
	case MODE_RESPAWNED: {
		float distance = Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition());
		if (wrecked || hidden || (distance > LoseDistance && ModeTime > 10.0f)) {
			StartPatrol();
		} else if (distance < LoseDistance * 0.75f) {
			Mode = MODE_CHASE;
			ModeTime = 0.0f;
		}
		break;
	}
	case MODE_CHASE: {
		float distance = Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition());
		float speed = Pursuit.Racer->GetVelocity().Mag();
		float range = (Max(speed, 160.0f * MPH) * (0.01f * MPH) + 1.0f) * AttackDistance;
		if (wrecked || hidden) {
			StartPatrol();
		} else if (distance > LoseDistance) {
			if (Pursuit.Racer->Virtual14() == 0)
				AUDIOMGR->FUN_0052b3c0(false);
			StartPatrol();
		} else if (distance < range) {
			if (Pursuit.Racer->Virtual14() == 0) {
				AUDIOMGR->FUN_0052b3b0(false);
				AUDIOMGR->FUN_0052b290(0);
			} else if (Pursuit.Racer->Virtual14() == 1 &&
				static_cast<aiOpponent *>(Pursuit.Racer)->Kind == aiOpponent::KIND_HOOKMAN) {
				AUDIOMGR->FUN_0052b2a0(0);
			}
			Mode = MODE_ATTACK;
			int index = aiCopMgr::GetPursuerIndex(&Pursuit, this);
			int side = index & 1 ? aiStateAttack::OTHER_SIDE : 0;
			int pick = 0;
			if (NumBehaviours > 1)
				pick = Random.irand() % NumBehaviours;
			int behaviour;
			for (behaviour = 0; behaviour < NUM_BEHAVIOURS && pick >= 0; behaviour++)
				if (Behaviours[behaviour])
					pick--;
			behaviour--;
			int flags = aiStateAttack::NOT_FIRST;
			if (index == 0)
				flags = aiStateAttack::FIRST;
			if (Pursuit.Racer->Virtual14() != 1) {
			switch (behaviour) {
			case ALONGSIDE:
				ChangeState(STATE_ATTACK, flags | (side | aiStateAttack::ALONGSIDE));
				break;
			case BLOCK:
				ChangeState(STATE_ATTACK, flags | (side | aiStateAttack::BLOCK));
				break;
			case NUDGE:
				ChangeState(STATE_ATTACK, flags | (side | aiStateAttack::NUDGE));
				break;
			default:
				ChangeState(STATE_ATTACK, flags | aiStateAttack::COP_RAM);
				break;
			}
			} else {
				ChangeState(STATE_ATTACK, flags | (side | aiStateAttack::ALONGSIDE));
			}
		}
		if (ModeTime > 5.0f && aiCopMgr::HasRoom(&Pursuit)) {
			CallOthers();
			ModeTime = 0.0f;
		}
		break;
	}
	case MODE_ATTACK: {
		float distance = Pursuit.Racer->GetObstacleMatrix().d.FlatDist(GetPosition());
		float speed = Pursuit.Racer->GetVelocity().Mag();
		float range = (Max(speed, 160.0f * MPH) * (0.01f * MPH) + 1.0f) * AttackDistance;
		if (hidden) {
			StartPatrol();
		} else if (wrecked) {
			// The first cop stays with the only player.
			if (aiCopMgr::GetPursuerIndex(&Pursuit, this) != 0 || PLAYERMGR->GetNumPlayers() > 1 ||
				PLAYERMGR->GetPlayer(0) == Pursuit.Racer)
				StartPatrol();
		} else if (Pursuit.Racer->GetVelocity().Mag() < StopSpeed && distance < AttackDistance * 2.0f) {
			Mode = MODE_ATTACK;
			if (aiCopMgr::GetPursuerIndex(&Pursuit, this) == 0)
				ChangeState(STATE_ATTACK, aiStateAttack::FIRST | aiStateAttack::NUDGE);
			else
				ChangeState(STATE_ATTACK, aiStateAttack::NOT_FIRST | aiStateAttack::NUDGE);
		} else if (distance > range * 1.1f) {
			Mode = MODE_CHASE;
			ChangeState(STATE_CHASE, 0);
		}
		break;
	}
	}
}
