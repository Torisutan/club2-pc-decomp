// The names are ours. The code is at 0x004BB590 to 0x004BBA0F. Only what other files use is declared.
#ifndef MCAI_CARSTUCK_H
#define MCAI_CARSTUCK_H

#include "vector/vector3.h"

class vehCarSim;

// Sees that a car of the computer hangs somewhere, and how it gets away.
class aiCarStuck {
public:
	enum { MODE_NONE, MODE_1, MODE_REVERSE, MODE_3, MODE_4 };	// a guess

	aiCarStuck(vehCarSim *carSim);                       // 0x004BB810

	void Reset();                                        // 0x004BB590
	void Update();                                       // 0x004BB9F0
	bool TakeTeleport();                                 // 0x004BB690, true once if only the way back to the route is left

	vehCarSim *CarSim;                                   // +0x00
	int NextMode;                                        // +0x04
	int Mode;                                            // +0x08
	float ModeTime;                                      // +0x0C
	float NextModeTime;                                  // +0x10
	int Unknown14;
	bool Unknown18;
	int Unknown1C[4];
	Vector3 Unknown2C[4];
	bool Teleport;                                       // +0x5C
};

#endif
