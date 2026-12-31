// The file name is pedmgr.cpp. The names are ours. Only what other files use is declared.
#ifndef MCPED_PEDMGR_H
#define MCPED_PEDMGR_H

#include "data/base.h"

class Matrix34;
class mcRaceBase;

class mcPedMgr : public datBase {
public:
	mcPedMgr();

	void Load();
	void SetDensity(int count);
	void ReleaseRace();
	void SetNumRacePaths(int count);                     // 0x00540A80
	void AddRacePeds(mcRaceBase *race);                  // 0x00541040
	void Update();
	void Reset();
	void FUN_00540e50();                                 // when the race begins
	void FUN_00540eb0();                                 // when the flythrough is cut short
	void SetPlayer(int index, const Matrix34 &matrix);   // 0x00540A70

	char Unknown04[0xE8];
};

extern mcPedMgr *PEDMGR;

#endif
