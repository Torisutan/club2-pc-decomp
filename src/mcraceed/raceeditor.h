// Names are ours, except the file name.
#ifndef MCRACEED_RACEEDITOR_H
#define MCRACEED_RACEEDITOR_H

#include "data/base.h"

class mcRaceEditor : public datBase {
public:
	static mcRaceEditor *Create();
	static void Destroy();
	static mcRaceEditor *Get();

	void Init();
	void Update();
	void Draw();
};

void FUN_0040e270();

struct mcEditorRace {
	char Name[13];
	unsigned short Unknown0E[0x68];
};

// The races of the player, as a save game holds them.
struct mcEditorRaces {
	enum { NumCities = 3, RacesPerCity = 15 };

	unsigned char Cities;                                // NumCities
	unsigned char RaceSize;                              // sizeof(mcEditorRace)
	bool Initialized;
	mcEditorRace Races[NumCities * RacesPerCity];
};

extern mcEditorRaces EditorRaces;

// While there is a race editor.
extern bool RaceEditorOpen;

// Reads the races of the player from their files.
void LoadEditorRaces();

#endif
