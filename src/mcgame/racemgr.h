// The file name is racemgr.c, and UpdatePauseUnpauseLocally is in a message of the exe; the other names are ours.
#ifndef MCGAME_RACEMGR_H
#define MCGAME_RACEMGR_H

#include "data/base.h"
#include "mcgame/racebase.h"

class sndControl;
class txtFontTex;

// Whether the type is 4 to 9.
bool FUN_0053d6d0(int type);
bool FUN_0053d6f0(int type);                             // types 7 to 9
bool FUN_0053d710(int type);                             // types 4 to 6

class mcRaceMgr : public datBase {
public:
	mcRaceMgr();
	~mcRaceMgr();

	static mcRaceMgr *Create();
	static void Destroy();

	bool Load();
	void PostLoad();
	void Update();
	void Reset();
	void Start();
	void Draw();                                         // empty

	mcRaceBase *Race;                                    // +0x04

private:
	void CreateRace();
	void Resume();
	void UpdatePauseUnpause();
	void UpdatePauseUnpauseLocally();

	sndControl *Sound;                                   // +0x08, for the pause button
	txtFontTex *Font;                                    // +0x0C
};

extern mcRaceMgr *RACEMGR;

#endif
