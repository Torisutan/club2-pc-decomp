// The file name is trainmanager.cpp. mcTrainManager and LoadCityTrains are in its messages; the other names are ours. Only what other files use is declared.
#ifndef MCAI_TRAINMANAGER_H
#define MCAI_TRAINMANAGER_H

#include "data/base.h"

class mcTrainManager : public datBase {
public:
	static void Create();
	static void Destroy();

	void LoadCityTrains(const char *city);
	void Update();
	void Reset();
	void Draw();
};

extern mcTrainManager *TRAINMGR;

void FUN_004e98e0();

#endif
