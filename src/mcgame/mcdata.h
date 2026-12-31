// The class name mcRaceConfig and its member NumViews are in the messages of the exe. The file name follows the messages
// "mcData: ...". The name mcGameState and the meaning of the states are from OpenMC2, src/mcGameState.hpp (GPL-3.0). The other
// names are ours.
#ifndef MCGAME_MCDATA_H
#define MCGAME_MCDATA_H

#include "data/base.h"

// What to race, and where.
class mcRaceConfig {
public:
	enum { CITY_LA, CITY_PARIS, CITY_TOKYO, CITY_NONE = 13 };
	enum { WEATHER_RAIN = 2 };
	enum { MaxPlayers = 8 };

	struct Player {
		int FUN_005407d0();                          // not 0 for a speedometer in km/h

		int Car;
		char Unknown04[0x10];
		int Color;                                   // +0x14
		int Unknown18;                               // +0x18, less than 0 without a controller
		int View;                                    // +0x1C, less than 0 without one
		int Unknown20;                               // +0x20, the same for the camera and the full screen effects
		bool Unknown24;
		int Team;                                    // +0x28, 1 or 2, 0 for the default
		int Unknown2C;
	};

	const char *GetCityName() const;
	const char *GetTimeOfDayName() const;
	const char *GetWeatherName() const;
	int GetPlayer() const { return Unknown159 ? Unknown15C : 0; }
	void SetMovieName(const char *name);
	void ChooseLoadingScreen();
	void Print();

	int City;                                            // +0x000
	int TimeOfDay;                                       // +0x004
	int Weather;                                         // +0x008
	int AmbientDensity;                                  // +0x00C
	int Unknown010;                                      // +0x010
	int Unknown014;                                      // +0x014
	int RaceType;                                        // +0x018
	int Unknown01C;
	int Teams;                                           // +0x020, not 0 for a race between two teams
	char Unknown024[0x14];
	bool Unknown038;                                     // +0x038
	bool Unknown039;                                     // +0x039
	int NumPlayers;                                      // +0x03C
	int NumViews;                                        // +0x040
	int Layout;                                          // +0x044
	bool Unknown048[16];                                 // +0x048
	char RaceName[0x80];                                 // +0x058
	char LoadingScreen[0x80];                            // +0x0D8
	bool Unknown158;                                     // +0x158
	bool Unknown159;                                     // +0x159
	int Unknown15C;                                      // +0x15C, a player's number
	bool Unknown160;                                     // +0x160
	bool Unknown161;                                     // +0x161
	bool Unknown162;                                     // +0x162
	bool Unknown163;                                     // +0x163
	bool Unknown164;                                     // +0x164
	bool UseCpvs;                                        // +0x165
	bool UseResources;                                   // +0x166
	int Unknown168;                                      // +0x168
	Player Players[MaxPlayers];                          // +0x16C
	char Unknown2EC[0x2C];
	char MovieName[0x20];                                // +0x318
	int Unknown338;                                      // +0x338
	int Unknown33C[33];                                  // +0x33C
	bool Unknown3C0;                                     // +0x3C0
	bool Unknown3C1;                                     // +0x3C1
};

extern mcRaceConfig NextRace;
extern mcRaceConfig CurrentRace;

enum { MODE_CAREER = 2, MODE_FRONTEND = 3 };
extern int GameMode;

extern int LanguageID;
extern bool AttractMode;

// The free memory of the current heap.
unsigned int GetFreeMemory();

extern const char *CityNames[];
extern const char *CarNames[];
extern const char *TimeOfDayNames[];
extern const char *WeatherNames[];

inline const char *mcRaceConfig::GetCityName() const { return CityNames[City]; }
inline const char *mcRaceConfig::GetTimeOfDayName() const { return TimeOfDayNames[TimeOfDay]; }
inline const char *mcRaceConfig::GetWeatherName() const { return WeatherNames[Weather]; }

// The settings of the game. Its methods AutoDetectSku and SetMode are named in the exe; these names are ours.
class mcConfig {
public:
	// Replaces the command line and keeps a copy of it.
	static void SetArgs(const char *args);
	static void InitArgs();                              // the locked things and the language
	static void InitRace();                              // the first race, from the command line
	static void InitHeap(const char *path, int heapSize, bool setRes, bool hierarchical, bool addExtension);
	static void ShutdownHeap();
	static void Begin(const char *archive);
	static void End();

	// Makes the next race the current one.
	static void StartRace();

	// For the full screen effects.
	static void CreateRenderTargets();
	static void FreeRenderTargets();
};

// What the game is doing: the part that every module sees. mcGameState has the rest.
class mcGameStateBase : public datBase {
public:
	enum State {
		STATE_NONE,
		STATE_BOOT,
		STATE_GAME,
		STATE_REPLAY,
		STATE_MOVIE,
		STATE_FRONTEND,
		STATE_RACE_EDITOR,
		STATE_CAR_VIEWER,
		STATE_QUIT
	};

	enum Request {
		REQUEST_NONE,
		REQUEST_PAUSE_SIMULATION,
		REQUEST_RESUME_SIMULATION,
		REQUEST_PAUSE_LOCALLY,
		REQUEST_RESUME,
		REQUEST_STEP_REPLAY,
		REQUEST_RESTART,
		REQUEST_START,
		REQUEST_RELOAD_RACE,
		REQUEST_CHANGE_AMBIENTS,
		REQUEST_CHANGE_CONDITIONS,
		REQUEST_RELOAD_CITY,
		REQUEST_CHANGE_CITY,
		REQUEST_REPLAY,
		REQUEST_END_RACE,
		REQUEST_MOVIE,
		REQUEST_END_MOVIE,
		REQUEST_FRONTEND,
		REQUEST_RELOAD_FRONTEND,
		REQUEST_RACE_EDITOR,
		REQUEST_CAR_VIEWER,
		REQUEST_LEAVE_CAR_VIEWER,
		REQUEST_QUIT
	};

	mcGameStateBase();
	virtual ~mcGameStateBase();

	static void Destroy();

	virtual void Post(int request) {}
	virtual void Update() {}
	virtual void Unknown0C() {}
	virtual void EnterState(int state) {}

	int State;                                           // +0x04
	bool PausedLocally;                                  // +0x08
	bool SimulationPaused;                               // +0x09
	bool StepReplay;                                     // +0x0A, one more frame
	bool Unknown0B;                                      // +0x0B
};

// The same object: the second one owns it.
extern mcGameStateBase *GAMESTATE;
extern mcGameStateBase *GameStateOwner;

#endif
