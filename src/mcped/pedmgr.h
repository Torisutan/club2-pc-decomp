// The file name is pedmgr.cpp. The names are ours. Only what other files use is declared.
#ifndef MCPED_PEDMGR_H
#define MCPED_PEDMGR_H

#include "data/base.h"

class mcPedMgr : public datBase {
public:
	mcPedMgr();

	void Load();
	void SetDensity(int count);
	void ReleaseRace();
	void Update();
	void Reset();

	char Unknown04[0xE8];
};

extern mcPedMgr *PEDMGR;

#endif
