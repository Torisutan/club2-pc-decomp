// The file name is racestate.cpp; the other names are ours.
#ifndef MCGAME_RACESTATE_H
#define MCGAME_RACESTATE_H

#include "data/base.h"

// The clock and the phase of the race.
class mcRaceState : public datBase {
public:
	virtual void SetState(int state);
	static mcRaceState *Create();

	virtual void Update();

	float GetTime() const { return Time; }

	enum { STATE_LOADED = 2, STATE_RACING = 4, STATE_FINISHED = 9 };

	int State;                                           // +0x04
	int Unknown08;                                       // +0x08
	float Time;                                          // +0x0C
	float Seconds;                                       // +0x10, of this frame
	bool Unknown14;                                      // +0x14
	float Unknown18;                                     // +0x18
	float Unknown1C;                                     // +0x1C
};

extern mcRaceState *RACESTATE;

#endif
