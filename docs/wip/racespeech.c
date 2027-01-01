// Rest of src/mcaudio/racespeech.c.

// 10 variants. This one (13 lines differ) has one test of lines more than retail, which also copies the lines to ecx before it passes them.
// 0x00534060
void mcRaceSpeech::Follow(int, int opponent)
{
	if (opponent < Lines.GetCount()) {
		Opponent = opponent;
		OpponentOnBike = OPPONENTMGR->Opponents[opponent].GetCar()->GetSim()->IsBike();
		int race = CurrentRace.FollowRaces[opponent];
		mcSpeechPair *lines = 0;
		if (PROGRESSMGR->IsRaceBeaten(CurrentRace.City, race) && Lines[opponent][LINE_WELCOME_BACK].HasPlaylist())
			lines = &Lines[opponent][LINE_WELCOME_BACK];
		if (!lines)
			lines = &Lines[opponent][LINE_START_FOLLOW];
		FollowLines = lines;
		if (Say(lines, 0.0f))
			FollowLines = 0;
	}
}

