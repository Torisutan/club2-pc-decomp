// The names are ours. The code is at 0x004BBA10 to 0x004BCEFF. Only what other files use is declared.
#ifndef MCAI_CARINPUT_H
#define MCAI_CARINPUT_H

#include "mcai/drivegoal.h"
#include "vehicle/input.h"

// The input of a car that the computer drives.
class aiCarInput : public vehInput {
public:
	void SetRaceLine(int raceLine);                      // 0x004BBC40
	void SetGoal(const aiDriveGoal &goal);               // 0x004BBC50

	int Unknown2C[2];
	short RaceLine;                                      // +0x034, the number of aiBrain
	aiDriveGoal Goal;                                    // +0x038
	int Unknown070[39];
	float ThrottleLimit;                                 // +0x10C
	bool HandbrakeAllowed;                               // +0x110, a guess
	bool UseSST;                                         // +0x111
	bool UseNitro;                                       // +0x112
	signed char UsePowerup;                              // +0x113, 1 forwards, -1 backwards
	bool Burnout;                                        // +0x114
	bool Unknown115;                                     // +0x115
	bool Unknown116;                                     // +0x116
	bool Unknown117;                                     // +0x117
};

#endif
