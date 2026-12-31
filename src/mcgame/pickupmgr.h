// The file name is pickupmgr.c. The names are ours. Only what other files use is declared.
#ifndef MCGAME_PICKUPMGR_H
#define MCGAME_PICKUPMGR_H

#include "data/fileio.h"

class mcPickupMgr : public parFileIO {
public:
	static void Create();
	static void Destroy();

	void Load(const char *name);
};

extern mcPickupMgr *PICKUPMGR;

#endif
