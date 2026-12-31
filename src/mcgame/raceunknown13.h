// The names are ours. Only what other files use is declared.
#ifndef MCGAME_RACEUNKNOWN13_H
#define MCGAME_RACEUNKNOWN13_H

#include "mcgame/racecheckpoint.h"

// A race of type 13.
class mcRaceUnknown13 : public mcRaceCheckpoint {
public:
	mcRaceUnknown13();

	int FUN_004951f0();                                  // how many cars are destroyed

	int Unknown10F8[14];                                 // +0x10F8
};

#endif
