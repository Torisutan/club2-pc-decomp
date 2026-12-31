// The file name is ambienttraffic.cpp. The class name is in the community list; the other names are ours. Only what other files use is declared.
#ifndef MCAI_AMBIENTTRAFFIC_H
#define MCAI_AMBIENTTRAFFIC_H

#include "data/base.h"

class aiAmbientTraffic : public datBase {
public:
	static void Create();
	static void Destroy();

	void Load(const char *city, int);
	void Reset();
	void Update();

	// Both let go of the vehicles that belong to a race.
	void FUN_004e7f30();
	void FUN_004e6540();
};

extern aiAmbientTraffic *TRAFFIC;

#endif
