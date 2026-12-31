// The file name is racectf.c. The class name is ours. Only what other files use is declared.
#ifndef MCGAME_RACECTF_H
#define MCGAME_RACECTF_H

#include "mcgame/racebase.h"
#include "vector/vector3.h"

// Capture the flag, type 10.
class mcRaceCTF : public mcRaceBase {
public:
	mcRaceCTF();

	void ShowResult();                                   // 0x00490500, tells the players who has won

	bool Unknown10E8[2];                                 // +0x10E8
	bool FlagVisible;                                    // +0x10EA, no car has it
	int Unknown10EC[5];
	Vector3 FlagPosition;                                // +0x1100
	int Unknown110C[3];
	Vector3 GoalPosition;                                // +0x1118
	int Unknown1124[25];
};

#endif
