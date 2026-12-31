// The file names are racemgr.c and racebase.c; the other names are ours.
#ifndef MCGAME_RACEMGR_H
#define MCGAME_RACEMGR_H

#include "data/base.h"

class Vector3;

// How far someone is in the race.
struct mcRaceProgress {
	int Unknown00;
	bool Finished;                                       // +0x04
	bool Arrested;                                       // +0x05
	bool Unknown06;
	bool ExtraTime;                                      // +0x07, there is more now
	float TimeLeft;                                      // +0x08
	float Time;                                          // +0x0C
	int Place;                                           // +0x10
	int LapsLeft;                                        // +0x14
	int Unknown18[6];
	int Drops;                                           // +0x30, brought in
	unsigned char Checkpoints;                           // +0x34, passed so far
	int Unknown38[5];
};

struct mcPlayerProgress : public mcRaceProgress {
	int Unknown4C[16];
};

struct mcTeamProgress {
	int Unknown00[2];
	int Drops;                                           // +0x08, brought in
	int Unknown0C[4];
};

// Whom the race is against.
struct mcRaceOpponent {
	signed char Car;                                     // +0x00
	int Unknown04;
	char Unknown08[2];
	bool Unknown0A;                                      // +0x0A, takes part
	int Unknown0C[28];
};

class mcRace : public datBase {
public:
	virtual void Unknown04();
	virtual void Unknown08();
	virtual void Unknown0C();
	virtual void Start();
	virtual void Unknown14();
	virtual void Unknown18();
	virtual void Unknown1C();
	virtual void Unknown20();
	virtual void Unknown24();
	virtual void Unknown28();
	virtual void Unknown2C();
	virtual void Unknown30();
	virtual void Unknown34();
	virtual void Unknown38();
	virtual void Unknown3C();
	virtual void Unknown40();
	virtual void Unknown44();
	virtual void Unknown48();
	virtual void Unknown4C();
	virtual void Unknown50();
	virtual void Unknown54();
	virtual void Unknown58();
	virtual void Unknown5C();
	virtual void Unknown60();
	virtual void Unknown64();
	virtual void Unknown68();
	virtual void Unknown6C();
	virtual void Unknown70();
	virtual void Unknown74();
	virtual void Unknown78();
	virtual void Unknown7C();
	virtual bool GetArrowTarget(int player, Vector3 &position);	// where the arrow of the hud points
	virtual void Unknown84();
	virtual void Unknown88();
	virtual void Unknown8C();
	virtual void Unknown90();
	virtual void Unknown94();
	virtual void Unknown98();
	virtual void Unknown9C();
	virtual void UnknownA0();
	virtual void UnknownA4();
	virtual int GetNumDrops();                           // to win, or 0

	void FUN_004869f0();                                 // draws the messages about saving

	const char *GetName() const { return Name; }
	int FUN_004857c0();
	const char *FUN_004857f0(int index);

	int Unknown04Data;                                   // +0x004
	int Type;                                            // +0x008
	int Unknown00C;                                      // +0x00C
	int Unknown010;
	int NumCheckpoints;                                  // +0x014
	int Unknown018;
	mcRaceOpponent *OpponentInfo;                        // +0x01C
	char Unknown020[0x68];
	mcPlayerProgress Players[8];                         // +0x088
	mcRaceProgress *Opponents;                           // +0x4E8
	mcRaceProgress **Racers;                             // +0x4EC, the players and the opponents
	mcTeamProgress Teams[3];                             // +0x4F0, the number of the first team is 1
	int NumLaps;                                         // +0x544
	int Unknown548;
	float TrafficDensity;                                // +0x54C
	int Unknown550;
	const char *Name;                                    // +0x554
	int Unknown558[7];
	bool Timed;                                          // +0x574, against the clock
};

// A race of type 13. Our name.
class mcRaceUnknown13 : public mcRace {
public:
	int FUN_004951f0();                                  // how many cars are destroyed
};

// Whether the type is 4 to 9.
bool FUN_0053d6d0(int type);

class mcRaceMgr : public datBase {
public:
	static void Create();
	static void Destroy();

	void Load();
	void PostLoad();
	void Update();
	void Reset();
	void Start();
	void Draw();                                         // empty

	mcRace *Race;                                        // +0x04
};

extern mcRaceMgr *RACEMGR;

#endif
