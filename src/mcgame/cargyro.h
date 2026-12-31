// The code is around 0x004DC040. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARGYRO_H
#define MCGAME_CARGYRO_H

#include "vehicle/gyro.h"

class vehCarSim;
class vehInput;

// What the gyros of the game add to the flags of vehGyro.
enum { GYRO_FLAG_80000 = 0x80000, GYRO_FLAG_100000 = 0x100000 };

class mcCarGyro : public vehGyro {
public:
	mcCarGyro();

	void Init(vehCarSim *carSim, const char *name);      // 0x004DC110

	vehInput *Input;                                     // +0x40
	int Unknown44[16];
	float RollSteeringLimit;                             // +0x84, of the front wheels while the car rolls
	int Unknown88[3];
};

class mcBikeGyro : public vehGyro {
public:
	mcBikeGyro();

	void Init(vehCarSim *carSim, const char *name);      // 0x004DD720

	vehInput *Input;                                     // +0x40
	int Unknown44[24];
};

#endif
