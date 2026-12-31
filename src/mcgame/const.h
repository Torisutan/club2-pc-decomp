// The file name is const.cpp and the class name mcCityData is in the messages of the exe. The other names are ours. Only what other files use is declared.
#ifndef MCGAME_CONST_H
#define MCGAME_CONST_H

// One race of a city, as the lists have it. Our name.
struct mcRaceInfo {
	enum { ANY_CAR = 33 };

	int Type;                                            // +0x00
	float AmbientDensity;                                // +0x04, a part of what fits on a road
	float PedestrianDensity;                             // +0x08
	char Unknown0C;
	signed char Weather;                                 // +0x0D
	signed char TimeOfDay;                               // +0x0E
	int Unknown10[3];
	int Car;                                             // +0x1C, ANY_CAR if the player may choose
};

// Some of the races, by their numbers. Our name.
struct mcRaceList {
	enum { MaxRaces = 30 };

	int Unknown00;
	int NumRaces;                                        // +0x04
	int CruiseRace;                                      // +0x08, or less than 0, a guess
	int Races[MaxRaces];                                 // +0x0C
};

// What the game knows about a city.
class mcCityData {
public:
	enum { MaxRaces = 60, MaxHookmen = 11 };

	const char *Name;                                    // +0x0000
	int Unknown0004[18];
	int NumRaces;                                        // +0x004C
	const char *RaceNames[MaxRaces];                     // +0x0050
	mcRaceInfo RaceInfo[MaxRaces];                       // +0x0140
	int NumHookmen;                                      // +0x08C0
	const char *HookmanNames[MaxHookmen];                // +0x08C4
	mcRaceList HookmanRaces[MaxHookmen];                 // +0x08F0
	mcRaceList Arcade;                                   // +0x0E9C, the first one is used at the start of the career, a guess
	mcRaceList OtherRaces;                               // +0x0F20, a guess
	int Unknown0FA4[181];                                // +0x0FA4
};

extern mcCityData CityData[];

// Reads the lists of races, cars and opponents of every city.
void LoadAllCityData();

// What kind of car a number stands for, by the table of the names (CarNames). Each city has its cars.
bool IsCopCar(int car);                                  // 0x0053D630, 29 to 31
bool IsBike(int car);                                    // 0x0053D650
bool IsLACar(int car);                                   // 0x0053D670, 0 to 9
bool IsParisCar(int car);                                // 0x0053D690, 10 to 18
bool IsTokyoCar(int car);                                // 0x0053D6B0, 19 to 28

#endif
