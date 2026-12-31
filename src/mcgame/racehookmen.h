// The file name is racehookmen.cpp. The names are ours. Only what other files use is declared.
#ifndef MCGAME_RACEHOOKMEN_H
#define MCGAME_RACEHOOKMEN_H

#include "mcgame/racebase.h"

// The races against the hookmen, type 1. Each has two parts.
class mcRaceHookmen : public mcRaceBase {
public:
	mcRaceHookmen(int count);

	bool FUN_00496030(int hookman, const char *city, const char *name);	// loads the part at +0x1108
	bool FUN_00496070(int hookman, const char *city, const char *name);	// loads the part at +0x1100
	void FUN_00495880();                                 // copies the opponents of the parts

	bool Unknown10E8;                                    // +0x10E8, there is no part at +0x1100
	bool Unknown10E9;                                    // +0x10E9, the same for +0x1108
	int Unknown10EC;
	bool Unknown10F0;                                    // +0x10F0
	int Unknown10F4[3];
	mcRaceBase *Unknown1100;                             // +0x1100, one for each hookman
	int *Unknown1104;
	mcRaceBase *Unknown1108;                             // +0x1108, the same
	int *Unknown110C;
	int Unknown1110[6];                                  // +0x1110
};

#endif
