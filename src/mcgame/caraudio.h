// The file name is caraudio.c. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARAUDIO_H
#define MCGAME_CARAUDIO_H

#include "vehicle/audio.h"

class mcCar;
class mcVolumeGroup;

class mcCarAudio : public vehAudio {
public:
	mcCarAudio(bool simple);

	void Init(mcCar *car, const char *name, mcVolumeGroup *group);	// 0x004D6F70
	void FUN_004d65b0();                                 // loads the bank of the engine, a guess
	void SetHorn(bool on);                               // 0x004D6830
	void SetSiren(bool on);                              // 0x004D6870

	char Unknown00C[0x5C];
	int Unknown068;                                      // +0x68, probably the sound of the boosts
	int Unknown06C;                                      // +0x6C, 1 for the slipstream turbo, 0 for nitro
	char Unknown070[0x32D];
	unsigned char Player;                                // +0x39D
	int Unknown3A0;
};

#endif
