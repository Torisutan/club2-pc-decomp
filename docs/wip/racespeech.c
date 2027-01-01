// Rest of src/mcaudio/racespeech.c.

// 10 variants. This one (13 lines differ) has one test of lines more than retail, which also copies the lines to ecx before it passes them.
// Round 9: With lines set back to 0 when there is no playlist 11 lines: only registers, and the copy of lines to ecx. 9 variants.
// Round 10: the assignment to FollowLines inside the call has no effect. Limit reached.
// 0x00534060
void mcRaceSpeech::Follow(int, int opponent)
{
	if (opponent < Lines.GetCount()) {
		Opponent = opponent;
		OpponentOnBike = OPPONENTMGR->Opponents[opponent].GetCar()->GetSim()->IsBike();
		int race = CurrentRace.FollowRaces[opponent];
		mcSpeechPair *lines = 0;
		if (PROGRESSMGR->IsRaceBeaten(CurrentRace.City, race)) {
			lines = &Lines[opponent][LINE_WELCOME_BACK];
			if (!lines->HasPlaylist())
				lines = 0;
		}
		if (!lines)
			lines = &Lines[opponent][LINE_START_FOLLOW];
		FollowLines = lines;
		if (Say(lines, 0.0f))
			FollowLines = 0;
	}
}

