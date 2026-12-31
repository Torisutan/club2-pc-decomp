// The file names are character.c for the rider; the driver is after it. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARDRIVER_H
#define MCGAME_CARDRIVER_H

#include "vehicle/driver.h"

class crSkeleton;
class vehCarSim;
class vehInput;

class mcCarDriver : public vehDriver {
public:
	mcCarDriver();
};

// The character on a motorcycle.
class mcRider : public vehDriver {
public:
	mcRider();

	void Init(vehCarSim *carSim, vehInput *input, const char *name, const char *type, const char *character, bool unknown);	// 0x004D9220
	void SetPaint(int paint);                            // 0x004D8F60
	void ChangePaint(int paint)                          // our name
	{
		Paint = paint;
		SetPaint(paint);
	}

	int Unknown0D8[3];
	crSkeleton *Skeleton;                                // +0x0E4
	int Unknown0E8[104];
	int Paint;                                           // +0x288
};

#endif
