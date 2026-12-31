// The file name is racedetonate.cpp and the class name is in a message of the exe. Only what other files use is declared.
#ifndef MCGAME_RACEDETONATE_H
#define MCGAME_RACEDETONATE_H

#include "mcgame/racebase.h"
#include "vector/vector3.h"

// Detonate, type 11.
class mcRaceDetonate : public mcRaceBase {
public:
	mcRaceDetonate();

	void ShowResult();                                   // 0x0048EBD0, tells the players who has won

	bool Unknown10E8[2];                                 // +0x10E8
	bool BombVisible;                                    // +0x10EA, no car has it
	int Unknown10EC[3];
	Vector3 BombPosition;                                // +0x10F8
	int Unknown1104[4];
	Vector3 GoalPosition;                                // +0x1114
	int Unknown1120[18];
};

#endif
