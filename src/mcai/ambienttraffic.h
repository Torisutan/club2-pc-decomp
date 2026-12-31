// The file name is ambienttraffic.cpp. The class name is in the community list; the other names are ours. Only what other files use is declared.
#ifndef MCAI_AMBIENTTRAFFIC_H
#define MCAI_AMBIENTTRAFFIC_H

#include "data/base.h"

class mcRaceBase;

class aiAmbientTraffic : public datBase {
public:
	static void Create();
	static void Destroy();

	void Load(const char *city, int);
	void Reset();
	void Update();
	void FUN_004e63d0(int);                              // 5 in a network game, else 4

	void SetNumRaceVehicles(int count);                  // 0x004E90C0
	void AddRaceVehicles(mcRaceBase *race);              // 0x004E9120

	// Both let go of the vehicles that belong to a race.
	void FUN_004e7f30();
	void FUN_004e6540();
};

extern aiAmbientTraffic *TRAFFIC;

#endif
