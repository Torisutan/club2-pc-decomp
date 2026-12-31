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

// Someone who races against the players, driven by the computer.
class aiOpponent : public aiDriver, public mcRacer {
public:
	int Unknown40[251];
};

#endif
