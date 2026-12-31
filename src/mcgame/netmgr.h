// The class name and WaitForSync are in the messages of the exe or in the community list. The other names are ours. Only what the rest of the game uses is declared: mcNetManagerDerived has 125 virtual functions.
#ifndef MCGAME_NETMGR_H
#define MCGAME_NETMGR_H

#include "net/peermanager.h"

class mcNetManager : public netPeerManager {
public:
	enum { PHASE_LOADED = 3, PHASE_READY = 5 };          // our names

	static mcNetManager *Create();
	static void Destroy();

	void WaitForSync(int phase);

	char UnknownC0[0x229];
	bool LoadingScreenAnimates;                          // +0x2E9
};

extern mcNetManager *NETMGR;

#endif
