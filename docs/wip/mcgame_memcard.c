// Functions of src/mcgame/memcard.c that are not EXACT yet; they need its includes and definitions.

// mcMemCard::AddFile: retail has inc [mem] for each of the two counters at the end, ours loads both, adds and stores. An inline
// function that adds one to an int & gives the same bytes, but nothing else points to one.
// Round 7: 4 more variants without effect.
// 0x00405F70
void mcMemCard::AddFile(const char *name)
{
	int index = NumFound;
	if (index < MaxSaves && name && !EndsWith(name, "editor")) {
		if (ReadFile(name, FILE_ENTRY)) {
			if (Saves[NumRead].Version == SAVE_VERSION) {
				Valid[index] = true;
				formatf(Entries[index].Name, MaxName, "%s", name);
				formatf(Entries[index].PlayerName, MaxPlayerName, "%s", Saves[index].Options.PlayerName);
				Entries[index].Unknown34 = Saves[NumRead].Progress.NextCity;
				Entries[index].Unknown38 = Saves[NumRead].Progress.CountBeatenRaces();
				Entries[index].Valid = true;
			} else {
				Valid[index] = false;
				formatf(Entries[index].Name, MaxName, "%s", name);
				formatf(Entries[index].PlayerName, MaxPlayerName, "%s", Saves[index].Options.PlayerName);
				Entries[index].Valid = false;
			}
		} else {
			Valid[index] = false;
			formatf(Entries[index].Name, MaxName, "%s", name);
			formatf(Entries[index].PlayerName, MaxPlayerName, "%s", Saves[index].Options.PlayerName);
			Entries[index].Valid = false;
		}
		NumFound++;
		NumRead++;
	}
}

// mcMemCard::DoCreate: edi and esi are swapped in the loop, so the registers after it differ too.
// Round 9: 3 variants: without the local progress 58 lines; int i before the for and the arguments of stricmp turned round: no effect (46 lines,
// only esi and edi, the index and its byte offset, are swapped).
// 0x00406360
void mcMemCard::DoCreate(int &result)
{
	mcProgressData &progress = PROGRESSMGR->GetData(true);
	Current.Version = SAVE_VERSION;
	Current.Options.Copy(Options);
	Current.Progress = progress;
	char name[64];
	sprintf(name, "%s", Current.Options.PlayerName);
	for (int i = 0; i < NumEntries; i++) {
		if (!stricmp(Entries[i].PlayerName, Current.Options.PlayerName)) {
			result = ERROR_EXISTS;
			State = STATE_IDLE;
			return;
		}
	}
	if (WriteFile(name, FILE_ALL)) {
		SetName(name);
		result = ERROR_NONE;
	} else {
		result = ERROR_FAILED;
	}
	State = STATE_IDLE;
}
