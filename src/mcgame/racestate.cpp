#include "mcgame/racestate.h"

#include "core/new.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "mcai/manager.h"
#include "mcai/railnetwork.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/racespeech.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "mcgame/memcard.h"
#include "mcgame/netmgr.h"
#include "mcgame/pausemenu.h"
#include "mcgame/playercamera.h"
#include "mcgame/playermgr.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racectf.h"
#include "mcgame/racedetonate.h"
#include "mcgame/racehookmen.h"
#include "mcgame/racemgr.h"
#include "mcgame/replaymgr.h"
#include "mchud/hud.h"
#include "mchud/popup.h"
#include "mchud/splash.h"
#include "mclevel/level.h"
#include "mclevel/pvs.h"
#include "mcped/pedmgr.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "vector/mathutil.h"

static const char *StateNames[] = {
	"Invalid",
	"Flythrough",
	"BeforeCountdown",
	"Countdown",
	"Racing",
	"FirstFinished",
	"AllFinished",
	"ShowSplashScreen",
	"ShowAbilitySplashScreen",
	"SaveToMemCard",
	"Results",
	"RaceOver"
};

// 0x00481A00
void mcRaceStateDerived::SkipFlythrough()
{
	if (!Unknown2A) {
		StateTime = BeforeCountdownLength;
		AUDIOMGR->StopSpeech();
		RACEMGR->Race->SkipFlythrough();
		OPPONENTMGR->FUN_004aa000();
		if (PEDMGR)
			PEDMGR->SkipStart();
	}
}

// 0x00481A50
void mcRaceStateDerived::UpdateBeforeCountdown(float seconds)
{
	if (!PAUSEMENU->Disconnected) {
		PLAYERMGR->EnableInput(false, true);
		PLAYERMGR->SetMode(1);
	}

	if (PLAYERMGR->GetPlayer(CurrentRace.GetPlayer())->GetCar()->GetInput()->GetFlag(mcInput::FLAG_LOOK_BACK) || CurrentRace.NumPlayers > 1)
		SkipFlythrough();

	StateTime += seconds;
	Time += seconds;
	Time = Min(Time, -CountdownLength);

	bool flying = RACEMGR->Race->UpdateFlythrough();
	if (!Unknown29 && !flying && StateTime >= BeforeCountdownLength) {
		if (NETMGR->IsActive()) {
			if (NETMGR->GetMyIndex() == 0)
				NETMGR->SendRaceState(STATE_COUNTDOWN);
		} else {
			RACESTATE->SetState(STATE_COUNTDOWN);
		}
		Unknown29 = false;
	}

	if (!flying) {
		for (int i = 0; i < CurrentRace.NumPlayers; i++) {
			if (CurrentRace.Players[i].View != -1 && GAMESTATE->State != mcGameStateBase::STATE_REPLAY && RACEMGR->Race->Unknown78() == 0 &&
				GetPlayer(i)->GetCamera())
				GetPlayer(i)->GetCamera()->GoToCurrent(3, 2.0f);
		}
	}
}

// 0x00481BD0
void mcRaceStateDerived::UpdateCountdown(float seconds)
{
	float last = Time;
	StateTime += seconds;
	Time += seconds;

	if (StateTime > 0.5f && !GAMESTATE->PausedLocally)
		PLAYERMGR->EnableInput(true, true);
	if (last < -3.0f && Time >= -3.0f)
		AUDIOMGR->StartRaceMusic();

	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (PLAYERMGR->IsValid(i) && ShowCountdown && CurrentRace.Players[i].View != -1) {
			if (last <= -3.0f && Time > -3.0f)
				GetPlayer(i)->GetHud()->GetSplash()->Start(hudSplashMgr::START_3);
			if (last <= -2.0f && Time > -2.0f)
				GetPlayer(i)->GetHud()->GetSplash()->Start(hudSplashMgr::START_2);
			if (last <= -1.0f && Time > -1.0f)
				GetPlayer(i)->GetHud()->GetSplash()->Start(hudSplashMgr::START_1);
		}
	}

	if (last <= 0.0f && Time > 0.0f) {
		if (NETMGR->IsActive()) {
			if (NETMGR->GetMyIndex() == 0)
				NETMGR->SendRaceState(STATE_RACING);
		} else {
			RACESTATE->SetState(STATE_RACING);
		}
	}
}

// 0x00481DB0
void mcRaceStateDerived::EnterFlythrough()
{
	PLAYERMGR->EnableInput(false, false);
	PLAYERMGR->SetMode(1);
	StateTime = 0.0f;
	Time = 0.0f;
}

// 0x00481DE0
void mcRaceStateDerived::EnterBeforeCountdown()
{
	Unknown2A = false;
	Displayf("Before countdown length: %.2f", BeforeCountdownLength);
	if (!PAUSEMENU->Disconnected) {
		PLAYERMGR->EnableInput(false, true);
		PLAYERMGR->SetMode(1);
	}

	float length = RACEMGR->Race->GetFlythroughLength();
	if (length > BeforeCountdownLength)
		BeforeCountdownLength = length;
	StateTime = 0.0f;
	if (WaitForSpeech && CountdownLength < 0.5f)
		CountdownLength = 0.5f;
	Unknown29 = false;
	Time = -(CountdownLength + BeforeCountdownLength);
	RACEMGR->Race->StartFlythrough();

	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (PLAYERMGR->IsValid(i) && CurrentRace.Players[i].View != -1) {
			GetPlayer(i)->SetHudVisible(false);
			GetPlayer(i)->GetCamera()->UseCinematicCamera = false;
		}
	}
}

// 0x00481EE0
void mcRaceStateDerived::EnterCountdown()
{
	float speech = AUDIOMGR->RaceBrief();
	if (!PAUSEMENU->Disconnected) {
		PLAYERMGR->EnableInput(false, true);
		PLAYERMGR->SetMode(1);
	}

	Displayf("countdown length: %.2f", CountdownLength);
	float length = speech - 1.2f;
	StateTime = 0.0f;
	if (WaitForSpeech && length > CountdownLength)
		Time = -length;
	else
		Time = -CountdownLength;
	if (Time >= -3.0f)
		AUDIOMGR->StartRaceMusic();

	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (PLAYERMGR->IsValid(i) && CurrentRace.Players[i].View != -1) {
			GetPlayer(i)->SetHudVisible(true);
			GetPlayer(i)->GetCamera()->UseCinematicCamera = false;
			if (GAMESTATE->State != mcGameStateBase::STATE_REPLAY && RACEMGR->Race->Unknown78() == 1 && GetPlayer(i)->GetCamera())
				GetPlayer(i)->GetCamera()->GoToCurrent(3, 2.0f);
			if (CurrentRace.RaceType == mcRaceConfig::TYPE_DESTROY) {
				hudSplashMgr *splash = GetPlayer(i)->GetHud()->GetSplash();
				if (!splash->IsActive(hudSplashMgr::HOOKMAN_WIDE)) {
					splash->SetText(hudSplashMgr::HOOKMAN_WIDE, STRINGTABLE.Get("CM_Destroy_Opponents")->Text);
					splash->Start(hudSplashMgr::HOOKMAN_WIDE);
				}
			}
		}
	}

	RAILNETWORK->Obstacles->FUN_004fba90();
	Unknown0069C7D4 = true;
}

// 0x004819F0
mcRaceStateDerived::~mcRaceStateDerived()
{
}

// 0x004820A0
void mcRaceStateDerived::EnterRacing()
{
	ExitAfterSave = false;
	AUDIOMGR->RaceStart();
	if (!GAMESTATE->PausedLocally) {
		PLAYERMGR->EnableInput(true, true);
		PLAYERMGR->SetMode(0);
	}
	if (LEVEL->Pvs)
		LEVEL->Pvs->Unknown000C = true;
	if (Time < -3.0f)
		AUDIOMGR->StartRaceMusic();
	StateTime = 0.0f;
	Time = 0.0f;

	mcRaceBase *race = RACEMGR->Race;
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (PLAYERMGR->IsValid(i)) {
			if (NETMGR->IsActive())
				race->Players[i].SetName(i);
			if (CurrentRace.Players[i].View != -1) {
				if (CurrentRace.Players[i].GetCinematicCamera())
					GetPlayer(i)->GetCamera()->UseCinematicCamera = true;
				else
					GetPlayer(i)->GetCamera()->UseCinematicCamera = false;

				if (CurrentRace.RaceType == mcRaceConfig::TYPE_LOSE_COPS) {
					GetPlayer(i)->GetHud()->GetSplash()->Start(hudSplashMgr::LOSE_COPS);
				} else if (GameMode == MODE_CAREER && CurrentRace.RaceType == mcRaceConfig::TYPE_HOOKMEN) {
					if (!((mcRaceHookmen *)RACEMGR->Race)->NoCruiseRaces) {
						const wchar_t *text = STRINGTABLE.Get("HM_FIND_HOOKMAN")->Text;
						GetPlayer(i)->GetHud()->GetSplash()->SetText(hudSplashMgr::HOOKMAN, text);
						GetPlayer(i)->GetHud()->GetSplash()->Start(hudSplashMgr::HOOKMAN);
					}
				} else {
					GetPlayer(i)->GetHud()->GetSplash()->Start(hudSplashMgr::START_GO);
				}

				if (RACEMGR->Race->Unknown78() == 2 && GetPlayer(i)->GetCamera())
					GetPlayer(i)->GetCamera()->GoToCurrent(3, 2.0f);
			}
		}
	}
	if (CurrentRace.Unknown159)
		race->Players[CurrentRace.Unknown15C].SetName(CurrentRace.Unknown15C);
	if (PEDMGR)
		PEDMGR->StartRace();
}

// 0x00573CA0
void mcRaceStateDerived::EnterFirstFinished()
{
	StateTime = 0.0f;
}

// 0x004822E0
void mcRaceStateDerived::EnterAllFinished()
{
	StateTime = 0.0f;
	mcRaceBase *race = RACEMGR->Race;
	if (GAMESTATE->State != mcGameStateBase::STATE_REPLAY)
		race->ReportResult(!race->Players[CurrentRace.GetPlayer()].Won);

	if (CurrentRace.RaceType == mcRaceConfig::TYPE_DETONATE) {
		if (NETMGR->IsActive()) {
			mcPlayerProgress *progress = &race->Players[NETMGR->GetMyIndex()];
			progress->TimeLeft = 0.0f;
			progress->Finished = true;
		}
		((mcRaceDetonate *)RACEMGR->Race)->ShowResult();
	} else if (CurrentRace.RaceType == mcRaceConfig::TYPE_CTF) {
		if (NETMGR->IsActive()) {
			mcPlayerProgress *progress = &race->Players[NETMGR->GetMyIndex()];
			progress->TimeLeft = 0.0f;
			progress->Finished = true;
		}
		((mcRaceCTF *)RACEMGR->Race)->ShowResult();
	}
}

// 0x004823A0
void mcRaceStateDerived::EnterShowSplashScreen()
{
	StateTime = 0.0f;
	RACEMGR->Race->ShowUnlockedCars();
}

// 0x004823C0
void mcRaceStateDerived::EnterShowAbilitySplashScreen()
{
	StateTime = 0.0f;
	AbilityTime = 5.0f;
	RACEMGR->Race->ShowUnlockedAbilities();
}

// 0x004823E0
void mcRaceStateDerived::EnterSaveToMemCard()
{
	Saving = false;
	StateTime = 0.0f;
	mcRaceBase *race = RACEMGR->Race;
	if (CurrentRace.NumViews <= 1 && GAMESTATE->State != mcGameStateBase::STATE_REPLAY) {
		if (MEMCARD->NeedsSave() == true && MEMCARD->HasName()) {
			if (MEMCARD->Save(1, 0, 0, 0, 0)) {
				Saving = true;
				race->SaveError = 0;
			}
		}
	} else {
		Saving = false;
	}
}

// 0x00482450
void mcRaceStateDerived::EnterResults()
{
	PLAYERMGR->EnableInput(false, true);
	PLAYERMGR->SetMode(3);
	StateTime = 0.0f;
	if (GAMESTATE->State != mcGameStateBase::STATE_REPLAY)
		RACEMGR->Race->Unknown98(true);
}

// 0x004824A0
void mcRaceStateDerived::EnterRaceOver()
{
	PLAYERMGR->EnableInput(false, true);
	PLAYERMGR->SetMode(3);
	StateTime = 0.0f;
	mcRaceBase *race = RACEMGR->Race;
	PAUSEMENU->RaceWon = race->Players[CurrentRace.GetPlayer()].Won;
	if (GAMESTATE->State == mcGameStateBase::STATE_REPLAY) {
		PAUSEMENU->Open("Race Over");
		return;
	}

	if (CurrentRace.RaceType != mcRaceConfig::TYPE_HOOKMEN && CurrentRace.RaceType != 3)
		PAUSEMENU->Open("Race Over");
	if (RACESTATE->State != STATE_SAVE_TO_MEM_CARD && PAUSEMENU->Popup->Active && CurrentRace.Unknown3C0) {
		// Chooses the first item of the menu.
		bool called = false;
		for (int i = 0; i < mcPopup::MaxItems && !called; i++) {
			datCallback *callback = PAUSEMENU->Popup->GetAcceptCallback(i);
			if (callback->IsSet()) {
				callback->Call(0);
				called = true;
			}
		}
	}
}

// 0x00482B80
void mcRaceStateDerived::EnterState(int state)
{
	Displayf("*****Changing State: from %s to %s", StateNames[State], StateNames[state]);
	switch (state) {
	case STATE_FLYTHROUGH: EnterFlythrough(); break;
	case STATE_BEFORE_COUNTDOWN: EnterBeforeCountdown(); break;
	case STATE_COUNTDOWN: EnterCountdown(); break;
	case STATE_RACING: EnterRacing(); break;
	case STATE_FIRST_FINISHED: EnterFirstFinished(); break;
	case STATE_ALL_FINISHED: EnterAllFinished(); break;
	case STATE_SHOW_SPLASH_SCREEN: EnterShowSplashScreen(); break;
	case STATE_SHOW_ABILITY_SPLASH_SCREEN: EnterShowAbilitySplashScreen(); break;
	case STATE_SAVE_TO_MEM_CARD: EnterSaveToMemCard(); break;
	case STATE_RESULTS: EnterResults(); break;
	case STATE_RACE_OVER: EnterRaceOver(); break;
	}
	State = state;
	Clock.Reset();
	Seconds = 0.0f;
}

// 0x00482C60
mcRaceStateDerived::mcRaceStateDerived()
{
	ExitAfterSave = false;
	Unknown28 = false;
	Unknown2A = false;
	AbilityTime = 0.0f;
	EnterState(STATE_INVALID);
}

// 0x00482C90
void mcRaceStateDerived::Create()
{
#line 90
	RACESTATE = RaceStateOwner = NEW mcRaceStateDerived;
}
