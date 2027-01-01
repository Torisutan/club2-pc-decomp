// The rest of src/mcgame/playermgr.c.

// Not exact: retail keeps an empty loop that steps through DeadPlayers without a load; ours is removed as a whole.
// Round 7: 5 variants; 10 lines differ.
// 0x00466FF0
void mcPlayerManager::UpdateDeadPlayers()
{
	for (int i = 0; i < NumPlayers; i++) {
		mcPlayer *player = DeadPlayers[i];
		if (player) {
		}
	}
}
