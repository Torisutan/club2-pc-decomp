// Close to retail, not exact. Belongs into src/mcgame/racestate.cpp, before EnterState.

// 0x004825B0, 1,488 bytes: the same instructions, only registers differ (4 lines with registers masked): from the first use of GAMESTATE without
// a network on the exe has eax, ecx, edx where ours has edx, eax, ecx. The int results are the errors of mcMemCard.
// 13 variants: if/else or ?: for each choice of seconds, the two conditions the other way round, 0 first, one Clock.Reset(), result at other places.
// Round 9: the two calls of Unknown98 in STATE_FIRST_FINISHED are written out (the compiler merges them, but sets ecx before the jump).
// Round 10, 4 variants: SimulationPaused, Unknown159 or State in a local: no effect. Limit reached.
// 0x004825B0
void mcRaceStateDerived::Update()
{
	mcRaceBase *race = RACEMGR->Race;
	int result = 0;
	float seconds;
	if (CurrentRace.Unknown159) {
		if (GAMESTATE->SimulationPaused) {
			seconds = 0.0f;
			Clock.Reset();
		} else {
			seconds = Clock.Time();
			Clock.Reset();
		}
	} else {
		seconds = GAMESTATE->SimulationPaused ? 0.0f : datTimeManager::GetSeconds();
	}
	Seconds = seconds;

	switch (State) {
	case STATE_FLYTHROUGH:
		break;

	case STATE_BEFORE_COUNTDOWN:
		UpdateBeforeCountdown(seconds);
		break;

	case STATE_COUNTDOWN:
		UpdateCountdown(seconds);
		break;

	case STATE_RACING:
		Time += seconds;
		StateTime += seconds;
		break;

	case STATE_FIRST_FINISHED:
		Time += seconds;
		StateTime += seconds;
		if (NETMGR->IsActive()) {
			hudSplashMgr *splash = GetPlayer(NETMGR->GetMyIndex())->GetHud()->GetSplash();
			if (race->Players[NETMGR->GetMyIndex()].Finished && !splash->IsActive(hudSplashMgr::WIN) && !splash->IsActive(hudSplashMgr::LOSE))
				race->Unknown98(true);
		} else if (StateTime >= 3.3f) {
			if (CurrentRace.Unknown159)
				race->Unknown98(true);
			else if (race->GetNumFinishedPlayers() == CurrentRace.GetNumPlayers())
				race->Unknown98(true);
			StateTime = 0.0f;
		}
		break;

	case STATE_ALL_FINISHED:
		Time += seconds;
		StateTime += seconds;
		if (StateTime >= 3.1f) {
			if (NETMGR->IsActive()) {
				hudSplashMgr *splash = GetPlayer(NETMGR->GetMyIndex())->GetHud()->GetSplash();
				if (race->Players[NETMGR->GetMyIndex()].Finished) {
					if (splash->IsActive(hudSplashMgr::WIN)) {
						Displayf("win was playing");
						splash->Stop(hudSplashMgr::WIN);
					}
					if (splash->IsActive(hudSplashMgr::WIN)) {	// WIN again, not LOSE, in the exe too
						Displayf("Lose was playing");
						splash->Stop(hudSplashMgr::LOSE);
					}
					RACESTATE->SetState(STATE_RESULTS);
				}
			} else if (GAMESTATE->State == mcGameStateBase::STATE_REPLAY && !GAMESTATE->SimulationPaused) {
				REPLAYMGR->StopPlayback();
			} else if (CurrentRace.Unknown159) {
				RACESTATE->SetState(STATE_RESULTS);
			} else {
				RACESTATE->SetState(STATE_SHOW_SPLASH_SCREEN);
			}
		}
		break;

	case STATE_SHOW_SPLASH_SCREEN: {
		Time += seconds;
		StateTime += seconds;
		hudSplashMgr *splash = GetPlayer(CurrentRace.GetPlayer())->GetHud()->GetSplash();
		if (!splash->IsActive(hudSplashMgr::WIN_RACE) && !splash->IsActive(hudSplashMgr::PREPARE))
			RACESTATE->SetState(STATE_SHOW_ABILITY_SPLASH_SCREEN);
		break;
	}

	case STATE_SHOW_ABILITY_SPLASH_SCREEN: {
		Time += seconds;
		StateTime += seconds;
		AbilityTime -= seconds;
		hudSplashMgr *splash = GetPlayer(CurrentRace.GetPlayer())->GetHud()->GetSplash();
		if (!splash->IsActive(hudSplashMgr::WIN_RACE) && !splash->IsActive(hudSplashMgr::PREPARE) &&
			!(AUDIOMGR->Speech->IsSpeaking() && AbilityTime > 0.0f))
			RACESTATE->SetState(STATE_SAVE_TO_MEM_CARD);
		break;
	}

	case STATE_SAVE_TO_MEM_CARD:
		Time += seconds;
		StateTime += seconds;
		if (!Saving) {
			if (ExitAfterSave) {
				if (NETMGR->GetMyIndex() == 0)
					NETMGR->Quit(1);
				else if (NETMGR->IsActive())
					NETMGR->Quit(2);
				GAMESTATE->Post(mcGameStateBase::REQUEST_FRONTEND);
				Displayf("Exit after save is set to true");
			} else {
				RACESTATE->SetState(STATE_RESULTS);
			}
		} else if (MEMCARD->GetResult(result)) {
			switch (result) {
			case 0:
				Saving = false;
				if (!ExitAfterSave) {
					Displayf("Exit after save is set to false");
					RACESTATE->SetState(STATE_RESULTS);
				}
				break;

			case -19:
				Displayf("*********** Mem card CHANGED!!! trying again...");
				if (MEMCARD->Save(1, 0, 0, 0, 0))
					Saving = true;
				race->SaveError = 0;
				break;

			case -20:
			case -16:
			case -12:
			case -9:
			case -7:
				race->SaveError = 1;
				break;

			// The numbers have no names here: mcMemCard has -9, a failure, and -15, there is such a file already.
			case -18:
			case -17:
			case -15:
			case -14:
			case -13:
			case -11:
			case -10:
			case -8:
				race->SaveError = 2;
				break;
			}
		}
		break;

	case STATE_RESULTS:
		Time += seconds;
		StateTime += seconds;
		if (StateTime >= 3.1f) {
			if (!NETMGR->IsActive() || NETMGR->GetPhase() != mcNetManager::PHASE_LOADING_GAME)
				race->Unknown98(true);
			StateTime = 0.0f;
		}
		if (CurrentRace.RaceType == mcRaceConfig::TYPE_HOOKMEN || CurrentRace.RaceType == 3 || CurrentRace.RaceType == mcRaceConfig::TYPE_LOSE_COPS)
			RACESTATE->SetState(STATE_RACE_OVER);
		break;

	case STATE_RACE_OVER:
		if (CurrentRace.RaceType == mcRaceConfig::TYPE_HOOKMEN || CurrentRace.RaceType == 3)
			PROGRESSMGR->PostRequest();
		StateTime += seconds;
		break;

	default:
		Quitf("mcRaceStateDerived::EnterState - invalid State");
	}
}
