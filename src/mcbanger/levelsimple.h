// The file name is levelsimple.cpp; the class name is ours. Only what other files use is declared.
#ifndef MCBANGER_LEVELSIMPLE_H
#define MCBANGER_LEVELSIMPLE_H

#include "ph/levelSimple.h"
#include "ph/simulator.h"

// The physics level of a city.
class mcLevelSimple : public phLevelSimple {
public:
	mcLevelSimple();

	void FUN_00479280();                                 // only in the rain
	void FUN_00479420();
	void FUN_00479680();                                 // undoes FUN_00479420
};

// The simulator of the game.
class mcSimulator : public phSimulator {
public:
	mcSimulator() {}

	virtual void Virtual04();                            // 0x0047A110
	virtual void Virtual08();                            // 0x00479870
};

#endif
