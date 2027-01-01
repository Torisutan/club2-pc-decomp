// Not exact yet, so not part of src/. Belongs into src/mcgame/racecheckpoint.cpp, before Unknown98 (0x0048C3A0).

#include "mcai/brain.h"
#include "mcai/pathgraph.h"

// Every block, call and constant is right. Only the registers differ: retail keeps splash in edi and this in ebx, we spill splash.
// The two copies of the code that names an opponent then end alike in retail and are merged from the call of GetOpponentIdentifier on.
// PlayerFinished had the same symptom until its texts were read with the inline txtStringData::GetText; there may be one more inline here.
// Tried without effect: one block with || or ?: for both cases without a hookman, buffers outside the loop, hud instead of splash as the
// local, inlines for State, View, "Unknown58" and the pair SetText/Start, CurrentRace.GetPlayer(), an early return or a nested if.
// 0x0048C090
void mcRaceCheckpoint::OpponentFinished(int opponent)
{
	USES_UNICODE;
	if (!OPPONENTMGR->GetOpponent(opponent)->Brain->PathGraph->IsAtEnd())
		Errorf("mcRaceCheckpoint:OpponentFinished - before finishing path");
	Displayf("mcRaceCheckpoint:OpponentFinished - %d, time %f, telports %d", opponent, RACESTATE->GetTime(),
		(int)OPPONENTMGR->GetOpponent(opponent)->Brain->Race->Teleports);

	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (CurrentRace.Players[i].View != -1 && RACESTATE->State != mcRaceState::STATE_SAVE_TO_MEM_CARD &&
			RACESTATE->State != mcRaceState::STATE_RESULTS && RACESTATE->State != mcRaceState::STATE_RACE_OVER) {
			hudSplashMgr *splash = GetPlayer(i)->GetHud()->GetSplash();
			wchar_t text[80];
			char name[80];
			if (opponent > 0) {
				GetOpponentIdentifier(name, CurrentRace.NumPlayers + opponent);
				swprintf(text, UNICODE_COPY("%s %s"), STRINGTABLE.Get(name)->GetText(), STRINGTABLE.Get("PL_Finished")->GetText());
			} else {
				const char *hookman = FUN_004857f0(0);
				if (hookman)
					swprintf(text, UNICODE_COPY("%s %s"), UNICODE_COPY(hookman), STRINGTABLE.Get("PL_Finished")->GetText());
				else {
					GetOpponentIdentifier(name, CurrentRace.NumPlayers + opponent);
					swprintf(text, UNICODE_COPY("%s %s"), STRINGTABLE.Get(name)->GetText(), STRINGTABLE.Get("PL_Finished")->GetText());
				}
			}
			splash->SetText(hudSplashMgr::FINISHED, text);
			splash->Start(hudSplashMgr::FINISHED);
		}
	}

	if (GAMESTATE->State == mcGameStateBase::STATE_REPLAY || RACESTATE->State == mcRaceState::STATE_RACE_OVER)
		return;
	if (CurrentRace.Unknown159) {
		int me = CurrentRace.Unknown15C;
		hudSplashMgr *splash = GetPlayer(me)->GetHud()->GetSplash();
		if (Players[me].Finished && !splash->IsActive(hudSplashMgr::WIN) && !splash->IsActive(hudSplashMgr::LOSE))
			Unknown98(true);
	} else {
		bool active = false;
		for (int i = 0; i < CurrentRace.NumPlayers; i++) {
			hudSplashMgr *splash = GetPlayer(i)->GetHud()->GetSplash();
			if (splash->IsActive(hudSplashMgr::WIN) || splash->IsActive(hudSplashMgr::WIN_RACE) || splash->IsActive(hudSplashMgr::LOSE) ||
				splash->IsActive(hudSplashMgr::PREPARE))
				active = true;
		}
		if (NumFinishedPlayers == CurrentRace.NumPlayers && RACESTATE->State == mcRaceState::STATE_RESULTS && !active)
			Unknown98(true);
	}
}
