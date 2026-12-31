// The names are ours. The code of these is after 0x004BD000. Only what aiOpponent uses is declared.
#ifndef MCAI_RACEBRAINS_H
#define MCAI_RACEBRAINS_H

#include "mcai/brain.h"

// For an opponent in a race.
class aiRaceBrain : public aiBrain {
public:
	aiRaceBrain(aiOpponent *opponent, aiPathGraph *pathGraph, aiShortcut *preRacePath, int paint);	// 0x004BF260

	int Unknown3D8[2];
};

// For the race to capture the flag.
class aiCTFBrain : public aiBrain {
public:
	aiCTFBrain(aiOpponent *opponent);                    // 0x004BD150

	int Unknown3D8[27];
};

// For the race with the bomb.
class aiDetonateBrain : public aiBrain {
public:
	aiDetonateBrain(aiOpponent *opponent);               // 0x004BDC40

	int Unknown3D8[28];
};

#endif
