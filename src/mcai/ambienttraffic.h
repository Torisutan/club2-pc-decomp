// The file name is ambienttraffic.cpp. The class name is in the community list; the other names are ours. Only what other files use is declared.
#ifndef MCAI_AMBIENTTRAFFIC_H
#define MCAI_AMBIENTTRAFFIC_H

#include "data/base.h"

class Vector3;
class mcRaceBase;

class aiAmbientTraffic : public datBase {
public:
	static void Create();
	static void Destroy();

	void Load(const char *city, int);
	void Reset();
	void Update();
	void FUN_004e63d0(int);                              // 5 in a network game, else 4

	void FUN_004e63f0(float);                            // sets three distances, larger for a smaller field of view

	void SetNumRaceVehicles(int count);                  // 0x004E90C0
	void AddRaceVehicles(mcRaceBase *race);              // 0x004E9120

	// What the host tells the others. ActivateVehicle returns less than 0, the others false if it cannot be done.
	int ActivateVehicle(int index, int type, unsigned short rail, float position, int variant);	// 0x004E6BD0
	bool SetVehiclePosition(int index, const Vector3 &position);	// 0x004E5C60
	bool SetNextRail(int index, unsigned short rail, unsigned short nextRail); // 0x004E5DB0
	bool ChangeLanes(int index, unsigned short fromRail, unsigned short toRail, float targetT);	// 0x004E5D00
	bool Deactivate(int index);                          // 0x004E72C0
	void NetworkingPostQuit(int peer);                   // 0x004E5B20, named in a message

	// Both let go of the vehicles that belong to a race.
	void FUN_004e7f30();
	void FUN_004e6540();
};

extern aiAmbientTraffic *TRAFFIC;

#endif
