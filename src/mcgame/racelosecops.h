// The file name is ours. The class name is in the messages of the exe. Only what other files use is declared.
#ifndef MCGAME_RACELOSECOPS_H
#define MCGAME_RACELOSECOPS_H

#include "mcgame/racecheckpoint.h"

// A race with the police behind the players until they get rid of them, type 12.
class mcRaceLoseCops : public mcRaceCheckpoint {
public:
	mcRaceLoseCops();

	int Unknown10F8[10];                                 // +0x10F8
};

#endif
