// The names are ours. The code is at 0x004BF2C0 to 0x004BF9B0. Only what other files use is declared.
#ifndef MCAI_OPPONENTFACTORY_H
#define MCAI_OPPONENTFACTORY_H

#include "vehicle/factory.h"

class aiOpponent;
class mcCar;

// Makes the car of an opponent.
class aiOpponentFactory : public vehFactory {
public:
	aiOpponentFactory(const char *name, int index, aiOpponent *opponent);	// 0x004BF2C0

	mcCar *Make();                                       // 0x004BF940

	int Index;                                           // +0x48
	aiOpponent *Opponent;                                // +0x4C
};

#endif
