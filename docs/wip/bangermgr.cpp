// 16 lines. 4 variants: the other order of player and found, a pointer or reference to the banger: 20 or more.
// Two registers are swapped (the player and the number of players), and in one address base and index.
// Round 8: 9 variants (GetPosition and GetMatrix, a local for the number of players, orders): none better. Limit reached.
// 0x00478300
void mcBangerManager::Update()
{
	int player = 0;
	bool found = false;
	for (int i = 0; i < PLAYERMGR->GetNumPlayers() && !found; i++) {
		if (!CurrentRace.Unknown159 || CurrentRace.Players[i].Controller != -1) {
			player = i;
			found = true;
		}
	}
	if (!found) {
		Errorf("mcBangerManager:Update - no player found to update");
		return;
	}
	Vector3 position = PLAYERMGR->GetPlayer(player)->GetMatrix().d;
	float distance2 = UpdateDistance2;
	bool addParticles = SWPTX->Birth;
	if (Unknown00662808) {
		PHLEVEL->SetCullSphere(position, sqrtf(distance2), 1 << phLevel::STATE_INACTIVE | 1 << phLevel::STATE_STATIC);
		for (phInst *inst = PHLEVEL->GetFirstCulled(); inst; inst = PHLEVEL->GetNextCulled()) {
			bool isBanger = inst->GetType() == mcBanger::BANGER;
			bool isPart = inst->GetType() == mcBangerPart::PART;
			mcBanger *banger = 0;
			if (isBanger)
				banger = (mcBanger *)inst;
			else if (!isPart)
				continue;
			if (position.FlatDist2(inst->Matrix.d) <= distance2 || banger && banger->Model.Type->Far) {
				if (isBanger) {
					banger->Update(addParticles);
				} else {
					mcBangerPart *part = (mcBangerPart *)inst;
					part->Prop.SetMatrix(&part->Matrix, false);
					if (part->Parent)
						part->Parent->UpdatePart(part);
				}
			}
		}
		for (int i = 0; i < NumRaceBangers; i++) {
			if (position.FlatDist2(RaceBangers[i].Matrix.d) > distance2 && !RaceBangers[i].Model.Type->Far)
				RaceBangers[i].Update(true);
		}
	}
	if (Unknown006968B4) {
		for (int i = 0; i < NumBangers; i++) {
			if (position.Dist2(Bangers[i].Matrix.d) <= distance2)
				Bangers[i].Update(true);
		}
		for (i = 0; i < NumRaceBangers; i++)
			RaceBangers[i].Update(true);
	}
}
