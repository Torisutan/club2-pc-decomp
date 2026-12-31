// Rest of src/mcaudio/racespeech.c. LoadRace (0x00531A40) is not written: it fills the tables of racespeech.h from the text at 0x0064B2B0.
// Update: only the registers of the last part differ (13 lines), from the call of IsBike on. The index of the traffic line is
// the original's: + goes before ?:, so it is always 1 or 0, never LINE_TRAFFIC_LIGHT.
// 0x00533270
void mcRaceSpeech::Update()
{
	if (!Control)
		return;

	if (Control->IsPlaying())
		Speaking = true;
	else {
		Speaking = false;
		SinceLine += datTimeManager::GetSeconds();
		SinceOther += datTimeManager::GetSeconds();
	}

	mcRaceMgr *raceMgr = RACEMGR;
	if (Paused || Quiet || !raceMgr)
		return;

	mcRaceBase *race = raceMgr->Race;
	if (BackupLeft && !Speaking) {
		if (Play(PoliceLines[BackupKind][POLICE_REQUEST_BACKUP], 4.0f, false, -1))
			BackupLeft = false;
	} else if (RespondLeft && !Speaking) {
		if (Play(PoliceLines[0][POLICE_RESPONDING], 1.0f, false, -1))
			RespondLeft = false;
	}

	if (race && !RaceOver && !LastCheckpoint && race->Unknown00C && Opponent >= 0) {
		mcRaceProgress *opponent = &race->Opponents[Opponent];
		if (opponent) {
			int opponentPlace = opponent->Place;
			int playerPlace = race->Players[0].Place;
			if (PlayerPlace == opponentPlace && OpponentPlace == playerPlace) {
				// They have just changed places.
				if (playerPlace > opponentPlace) {
					vehCarSim *sim = OPPONENTMGR->Opponents[Opponent].GetCar()->GetSim();
					carSSTurbo *turbo = sim->SSTurbo;
					carNitro *nitro = sim->Nitro;
					if (turbo && turbo->Active)
						Say(&Lines[Opponent][LINE_HOOK_SST], 5.0f);
					else if (nitro && nitro->Active)
						Say(&Lines[Opponent][LINE_HOOK_NITRO], 5.0f);
				} else if (playerPlace < opponentPlace) {
					int player = CurrentRace.Unknown159 ? CurrentRace.Unknown15C : 0;
					if (PLAYERMGR->IsValid(player)) {
						vehCarSim *sim = PLAYERMGR->GetPlayer(player)->GetCar()->GetSim();
						carSSTurbo *turbo = sim->SSTurbo;
						carNitro *nitro = sim->Nitro;
						if (turbo && turbo->Active)
							Say(&Lines[Opponent][LINE_SST], 5.0f);
						else if (nitro && nitro->Active)
							Say(&Lines[Opponent][LINE_NITRO], 5.0f);
					}
				}
			} else {
				int player = CurrentRace.Unknown159 ? CurrentRace.Unknown15C : 0;
				if (PLAYERMGR->IsValid(player)) {
					carSSTurbo *turbo = PLAYERMGR->GetPlayer(player)->GetCar()->GetSim()->SSTurbo;
					mcCar *car = OPPONENTMGR->Opponents[Opponent].GetCar();
					if (turbo) {
						if (turbo->Leader == car) {
							if (turbo->Charge > 0.5f)
								Say(&Lines[Opponent][LINE_CHARGING], 10.0f);
						} else if (turbo->Follower == car) {
							carSSTurbo *other = car->GetSim()->SSTurbo;
							if (other && other->Charge > 0.5f)
								Say(&Lines[Opponent][LINE_HOOK_CHARGING], 10.0f);
						}
					}
				}
			}
			PlayerPlace = playerPlace;
			OpponentPlace = opponentPlace;
		}

		if (FollowLines) {
			if (Speaking)
				return;
			if (SinceLine > 0.5f) {
				Say(FollowLines, 0.0f);
				FollowLines = 0;
			}
		}
	}

	if (!Speaking && SinceLine > GenericDelay && !RaceOver && !LastCheckpoint) {
		mcSpeechPair *lines = 0;
		if (Opponent >= 0) {
			if (TrafficLeft && !(LocalRandom.irand() & 4)) {
				if (race) {
					bool heavy = race->TrafficDensity >= HeavyTraffic;
					lines = &Lines[Opponent][LINE_TRAFFIC_LIGHT + heavy ? 1 : 0];
					if (!lines->HasPlaylist())
						lines = 0;
				}
				TrafficLeft = false;
			}
			if (!lines) {
				if (ConditionsLeft && Lines[Opponent][LINE_CONDITIONS].HasPlaylist() && (LocalRandom.irand() & 4) == 1) {
					lines = &Lines[Opponent][LINE_CONDITIONS];
					ConditionsLeft = false;
				} else if (Lines[Opponent][LINE_GENERIC_FOLLOW].HasPlaylist())
					lines = &Lines[Opponent][LINE_GENERIC_FOLLOW];
				else if (Lines[Opponent][LINE_GENERIC].HasPlaylist())
					lines = &Lines[Opponent][LINE_GENERIC];
			}
		} else if (BreakLines[BREAK_CRUISE] && SinceLine > CruiseDelay)
			Play(BreakLines[BREAK_CRUISE], 1.0f, false, -1);

		int player = CurrentRace.Unknown159 ? CurrentRace.Unknown15C : 0;
		if (lines && lines->HasPlaylist())
			Say(lines, 1.0f);
		else if (IsBike(CurrentRace.Players[player].Car) && GenericDelay * 8.0f < SinceLine) {
			int random = LocalRandom.irand();
			mcPlaylist *playlist = 0;
			int line = random % 4;
			if (line != POLICE_WHACKY || (random & 7) == 6)
				playlist = PoliceLines[0][line];
			Play(playlist, 1.0f, false, -1);
		}
	}
}

// Follow: the original copies the chosen lines to a second register before it passes them, and jumps out of the test the other way.
// 0x00534060
void mcRaceSpeech::Follow(int, int opponent)
{
	if (opponent < Lines.GetCount()) {
		Opponent = opponent;
		OpponentOnBike = OPPONENTMGR->Opponents[opponent].GetCar()->GetSim()->IsBike();
		mcSpeechPair *lines;
		if (PROGRESSMGR->IsRaceBeaten(CurrentRace.City, CurrentRace.FollowRaces[opponent]) && Lines[opponent][LINE_WELCOME_BACK].HasPlaylist())
			lines = &Lines[opponent][LINE_WELCOME_BACK];
		else
			lines = &Lines[opponent][LINE_START_FOLLOW];
		FollowLines = lines;
		if (Say(lines, 0.0f))
			FollowLines = 0;
	}
}

