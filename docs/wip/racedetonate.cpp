// Parts of src/mcgame/racedetonate.cpp that are not exact yet. They were tested at their places in that file. DrawDamage needs gfx/vgl.h.
// ResetCarsLocal needs mcgame/playercamera.h. It is after EndRound, DrawDamage after DrawNames.

#include "mcgame/playercamera.h"

// ResetCarsLocal: the same instructions, in another order in one place: retail loads StartPosition.y, z and w earlier, before the
// value of Powerup is stored. The type of start (members, Set, constructor, =) and its place made no difference.
// Round 8: 10 variants (place of start, getters, constructor, Set): 10 lines stay, frame right. Limit reached.
// Round 10: CurrentRace.Unknown15C in a local: 18 lines.
// 0x0048E800
void mcRaceDetonate::ResetCarsLocal()
{
	for (int i = 0; i < RACERS->Count; i++) {
		mcRacer *racer = RACERS->Racers[i];
		if (!racer)
			continue;
		mcCar *car = racer->GetCar();
		if (car->GetSim()->Mode == vehCarSim::MODE_UNKNOWN1)
			continue;
		// These survive the reset.
		int charges = car->GetSim()->Nitro->Charges;
		int powerup = car->Pickups->Powerup;
		const Matrix34 &matrix = ResetMatrices[i];
		Vector4 start = racer->StartPosition;
		Vector3 eulers = matrix.GetEulers("zxy");
		Vector4 position;
		position.x = matrix.d.x;
		position.y = matrix.d.y;
		position.z = matrix.d.z;
		position.w = eulers.y;
		racer->SetStartPosition(position);
		racer->Reset();
		car->GetSim()->Nitro->Charges = charges;
		car->Pickups->TakePowerup(powerup, 0, false);
		racer->SetStartPosition(start);
		Printf("mcRaceDetonate::ResetCarsLocal %d\n", i);
		if (i < PLAYERMGR->GetNumPlayers()) {
			PLAYERMGR->GetPlayer(i)->StartHandOfGod();
			if (PLAYERMGR->GetPlayer(i)->GetCamera())
				PLAYERMGR->GetPlayer(i)->GetCamera()->Reset();
		}
	}
	if (CurrentRace.Unknown159) {
		mcPlayer *local = PLAYERMGR->GetPlayer(CurrentRace.Unknown15C);
		if (local->Hud->IsChatActive())
			local->Hud->SetChatActive(false);
		if (GAMESTATE->PausedLocally) {
			GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
			PLAYERMGR->EnableInput(true, true);
			PAUSEMENU->CloseAllBut(0);
		}
	}
	WaitForNet = false;
}
