// Parts of src/mcgame/racectf.c that are not exact yet. They were tested at their places in that file.

// KillPlayer: the same instructions, but the block "end = player + 1" is before the loop, while retail has it inside the loop, after
// WaitForNet = false.
// Round 7: 4 more variants without effect.
// Round 9: 3 more: end = player + 1 as the initial value 3 lines but one instruction less; if (player != 0) first 10; ? : for end no effect.
// Round 10, 5 variants: a pair start and end 13, i outside the loop 13, continue or separate tests of player == 0: the same 4 lines. Limit reached.
// 0x00491120
void mcRaceCTF::KillPlayer(int player)
{
	if (CurrentRace.Unknown159) {
		int end;
		if (player == 0) {
			if (Carrier) {
				WaitForPickup = false;
				WaitForNet = false;
				DropFlag(-1, CurrentRoute->Flag);
			}
			end = PLAYERMGR->GetNumPlayers();
		} else
			end = player + 1;
		for (int i = player; i < end; i++) {
			if (i == CurrentRace.Unknown15C)
				WaitForNet = false;
			else if (RACERS->Racers[i]) {
				mcRacer *racer = RACERS->Racers[i];
				mcCar *car = racer->GetCar();
				if (racer == LastCarrier)
					LastCarrier = 0;
				if (car == LastCar)
					LastCar = 0;
				if (racer == Carrier) {
					Carrier = 0;
					if (NETMGR->GetMyIndex() == 0)
						NETMGR->SendDropFlag(-1, CurrentRoute->Flag, RACESTATE->GetTime());
				}
			}
		}
	}
	mcRaceBase::KillPlayer(player);
}
