// The file name is carmanager.c; the names are ours. Only what other files use is declared.
#ifndef MCGAME_CARMANAGER_H
#define MCGAME_CARMANAGER_H

#include "data/base.h"

class mcCarManager : public datBase {
public:
	static void Create(int size);
	static void Destroy();
};

#endif
