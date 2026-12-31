// The code is around 0x004DBA20. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARSTUCK_H
#define MCGAME_CARSTUCK_H

#include "vehicle/stuck.h"

class vehCarSim;
class vehInput;

class mcCarStuck : public vehStuck {
public:
	mcCarStuck();

	void Init(vehCarSim *carSim, vehInput *input, const char *name);	// 0x004DBA80

	int Unknown48[3];
	vehInput *Input;                                     // +0x54
};

#endif
