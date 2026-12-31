// The file name is const.cpp and the class name mcCityData is in the messages of the exe. The other names are ours. Only what other files use is declared.
#ifndef MCGAME_CONST_H
#define MCGAME_CONST_H

// What the game knows about a city.
class mcCityData {
public:
	enum { MaxRaces = 60, MaxHookmen = 11 };

	const char *Name;                                    // +0x0000
	int Unknown0004[18];
	int NumRaces;                                        // +0x004C
	const char *RaceNames[MaxRaces];                     // +0x0050
	int Unknown0140[480];                                // +0x0140
	int NumHookmen;                                      // +0x08C0
	const char *HookmanNames[MaxHookmen];                // +0x08C4
	int Unknown08F0[366];
	int ArcadeRace;                                      // +0x0EA8, the one that the start of the career uses, a guess
	int Unknown0EAC[243];                                // +0x0EAC
};

extern mcCityData CityData[];

// Reads the lists of races, cars and opponents of every city.
void LoadAllCityData();

// What kind of car a number stands for.
bool IsBike(int car);

#endif
