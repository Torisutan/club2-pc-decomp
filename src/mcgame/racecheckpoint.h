// The file name is racecheckpoint.cpp and the class name is in the messages of the exe. Only what other files use is declared.
#ifndef MCGAME_RACECHECKPOINT_H
#define MCGAME_RACECHECKPOINT_H

#include "mcgame/racebase.h"

class sndControl;

// A race through checkpoints, types 4 to 9.
class mcRaceCheckpoint : public mcRaceBase {
public:
	mcRaceCheckpoint(int type);

	int Unknown10E8[3];                                  // +0x10E8
	sndControl *Sound;                                   // +0x10F4
};

#endif
