// mcProgressManager and SetupNextCareerRace are in the messages of the exe, the file name is progressmanager.c. FUN_0053bde0 is unknown.
#ifndef MCGAME_PROGRESSMANAGER_H
#define MCGAME_PROGRESSMANAGER_H

#include "data/base.h"

class mcProgress {
public:
	int GetLastCity(int);                                // 0x0053EA50

	// What the player can do with the car. With true only what the first of two rules says; the parameter is unknown.
	bool IsBoostUnlocked();                              // 0x0053FD30
	bool FUN_0053fd50(bool);
	bool IsSlipstreamUnlocked(bool);                     // 0x0053FDA0
	bool IsBurnoutUnlocked(bool);                        // 0x0053FDF0
	unsigned __int64 GetUnlockedCars();                  // 0x0053FED0, a bit for each car
	bool IsGyroUnlocked(bool);                           // 0x0053FE40
	bool IsRaceOpen(int city, int race);                 // 0x0053E9B0, false for the race of a hookman who is not beaten yet
	bool IsCityOpen(int city, bool);                     // 0x0053E960
	bool IsRaceCustomizable(int city, int race);         // 0x0053EA00, our name: false for a career race that is not beaten yet
	bool IsCarUnlocked(int car);                         // 0x0053FCE0

	int GetLastUnlockedCar(bool, bool career);           // 0x0053FE90, career: only those of the career

	// Whether there is at least one unlocked car of the kind. Our names.
	bool HasLACar();                                     // 0x0053FF10
	bool HasParisCar();                                  // 0x0053FF40
	bool HasTokyoCar();                                  // 0x0053FF70
	bool HasBike();                                      // 0x0053FFA0
	bool HasCopCar();                                    // 0x0053FFD0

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

	enum { RESULT_WON, RESULT_LOST };                    // our names

	void ReportRaceResult(int result);                   // 0x0053C8E0, there are results up to 3
	void SetupNextCareerRace();
	void FUN_0053bde0();
	void FUN_0053c160(unsigned char hookman);            // the next race is the one against him, a number of CurrentRace
	void SetRace(int city, int race);                    // 0x0053BDC0, the next one
	bool FUN_0053c1d0(unsigned char &hookman);           // false if there is none to race against
	bool FUN_0053bd20(int city, int index, bool);
	bool IsRaceBeaten(int city, int index);              // 0x0053BBD0
	int FUN_0053bcd0();                                  // how many races there are in all cities to count for the progress
	int FUN_0053c270();                                  // +0x28 as a number, a byte. Not 0 after the career

	mcProgressData &GetData(bool);                       // 0x0053BB00
	void FUN_0053bb10();                                 // forgets the last race
	void FUN_0053bb50();                                 // clears +0x04 and +0x10
	void Reset();                                        // 0x0053C340

	int Unknown04[5];
	mcProgressData Data;                                 // +0x18
	bool Changed;                                        // +0x50, since the last save
	mcProgress Progress;                                 // +0x54
};

extern mcProgressManager *PROGRESSMGR;

#endif
