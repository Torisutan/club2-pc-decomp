// Functions of src/mcgame/mcPickUpManager.cpp that are not exact yet.
#include "../../src/mcgame/mcPickUpManager.cpp"

// 4 variants. Ours keeps the constant 1 in edx for the two flags and the number of laps, so opponent gets esi and other registers follow.
// The exe writes the 1 each time and has opponent in edx.
// 0x00528510
void mcPickUpManager::TestOpponent(int opponent)
{
	if (Cells) {
		mcRacer *racer = OPPONENTMGR->GetOpponent(opponent);
		mcCar *car = racer->GetCar();
		int powerUp = car->Pickups->Powerup;
		carNitro *nitro = car->GetSim()->Nitro;
		bool hasPowerUp = powerUp != mcCarPickups::NoPowerup;
		bool nitroFull = false;
		if (nitro && nitro->Charges >= nitro->MaxCharges) {
			nitroFull = true;
			if (hasPowerUp)
				return;
		}
		mcRaceProgress &progress = RACEMGR->Race->Opponents[opponent];
		bool lastLap = progress.LapsLeft <= 1 && progress.Checkpoints > 0;
		int cellX = 0;
		int cellZ = 0;
		Vector3 position = car->Matrix.d;
		position.x += 40.0f;
		position.z += 40.0f;
		LEVEL->GetCell(position, cellX, cellZ);
		cellX >>= 1;
		cellZ >>= 1;
		for (int z = cellZ - 1; z <= cellZ; z++) {
			for (int x = cellX - 1; x <= cellX; x++) {
				int cell = z * CellsX + x;
				if (cell >= 0 && cell < NumCells) {
					for (mcPickUp *pickup = Cells[cell]; pickup; pickup = pickup->Next) {
						int powerUp = pickup->PowerUp;
						if (hasPowerUp && powerUp != mcPowerUpMgr::NITRO)
							continue;
						if (lastLap && pickup->OnlyLastLap)
							continue;
						if (nitroFull && powerUp == mcPowerUpMgr::NITRO)
							continue;
						if (Test(-1, racer, pickup))
							return;
					}
				}
			}
		}
	}
}

// 10 variants. The same as in TestOpponent: the exe has no register for the 1, but dl for hasPowerUp.
// 0x005286E0
void mcPickUpManager::TestPlayer(int player)
{
	if (Cells && PLAYERMGR->IsValid(player)) {
		mcRacer *racer = GetPlayer(player);
		mcCar *car = racer->GetCar();
		int powerUp = car->Pickups->Powerup;
		carNitro *nitro = car->GetSim()->Nitro;
		bool hasPowerUp = powerUp != mcCarPickups::NoPowerup;
		bool nitroFull = false;
		if (nitro && nitro->Charges >= nitro->MaxCharges) {
			nitroFull = true;
			if (hasPowerUp)
				return;
		}
		mcRaceProgress &progress = RACEMGR->Race->Players[player];
		bool lastLap = progress.LapsLeft <= 1 && progress.Checkpoints > 0;
		int cellX = 0;
		int cellZ = 0;
		Vector3 position = car->Matrix.d;
		position.x += 40.0f;
		position.z += 40.0f;
		LEVEL->GetCell(position, cellX, cellZ);
		cellX >>= 1;
		cellZ >>= 1;
		for (int z = cellZ - 1; z <= cellZ; z++) {
			for (int x = cellX - 1; x <= cellX; x++) {
				int cell = z * CellsX + x;
				if (cell >= 0 && cell < NumCells) {
					for (mcPickUp *pickup = Cells[cell]; pickup; pickup = pickup->Next) {
						int powerUp = pickup->PowerUp;
						if (hasPowerUp && powerUp != mcPowerUpMgr::NITRO)
							continue;
						if (lastLap && pickup->OnlyLastLap)
							continue;
						if (nitroFull && powerUp == mcPowerUpMgr::NITRO)
							continue;
						if (Test(player, racer, pickup))
							return;
					}
				}
			}
		}
	}
}
