// The file name is opponent.cpp. aiOpponent and Init are in its messages; the other names are ours, the same as in mcaudio/mcgame.h.
// Only what other files use is declared.
#ifndef MCAI_OPPONENT_H
#define MCAI_OPPONENT_H

#include "mcgame/racer.h"

class aiDriver {
public:
	virtual ~aiDriver();

	int Unknown04[2];
};

// What an opponent does. For a cop, Virtual24 says whether the lights on the roof are on.
class aiUnknown58 {
public:
	virtual ~aiUnknown58();
	virtual void Virtual04();
	virtual void Virtual08();
	virtual void Virtual0C();
	virtual void Virtual10();
	virtual void Virtual14();
	virtual void Virtual18();
	virtual void Virtual1C();
	virtual void Virtual20();
	virtual int Virtual24();
	bool FUN_004afa50();

	int Unknown04;
	int Unknown08;                                       // +0x08
	int Unknown0C[3];
	signed char Hookman;                                 // +0x18, a number in the city, less than 0 for others
	int Unknown1C;
	float DistanceToPlayer;                              // +0x20, how much closer to the finish than the last player, a guess
};

// Someone who races against the players, driven by the computer.
class aiOpponent : public aiDriver, public mcRacer {
public:
	enum { KIND_COP = 3 };

	int Unknown40[6];
	aiUnknown58 *Unknown58;                              // +0x58
	int Unknown5C[2];
	int Kind;                                            // +0x64
	int Unknown68[241];
};

#endif
