// mcProgressManager and SetupNextCareerRace are in the messages of the exe, the file name is progressmanager.c. FUN_0053bde0 is unknown.
#ifndef MCGAME_PROGRESSMANAGER_H
#define MCGAME_PROGRESSMANAGER_H

#include "data/base.h"

class mcProgress {
public:
	int GetLastCity(int);                                // 0x0053EA50

	int Unknown00;
};

// What a save game holds.
struct mcProgressData {
	int FUN_0053c2a0();                                  // counts something in the last 24 bytes

	int Unknown00[5];
	int Unknown14;                                       // +0x14
	int Unknown18[8];
};

class mcProgressManager : public datBase {
public:
	static void Create();
	static void Destroy();

	void SetupNextCareerRace();
	void FUN_0053bde0();
	bool FUN_0053bd20(int city, int index, bool);
	bool IsRaceBeaten(int city, int index);              // 0x0053BBD0

	mcProgressData &GetData(bool);                       // 0x0053BB00
	void FUN_0053bb10();                                 // forgets the last race

	int Unknown04[5];
	mcProgressData Data;                                 // +0x18
	bool Changed;                                        // +0x50, since the last save
	mcProgress Progress;                                 // +0x54
};

extern mcProgressManager *PROGRESSMGR;

#endif
