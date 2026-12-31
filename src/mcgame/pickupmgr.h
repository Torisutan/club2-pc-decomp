// The file name is pickupmgr.c. The class name is in the exe (GetClassName, 0x00491CE0). The other names are ours. Only what other files use is declared.
#ifndef MCGAME_PICKUPMGR_H
#define MCGAME_PICKUPMGR_H

#include "data/fileio.h"

class mcPowerUpMgr : public parFileIO {
public:
	static void Create();
	static void Destroy();

	void Load(const char *name);
};

extern mcPowerUpMgr *POWERUPMGR;

#endif
