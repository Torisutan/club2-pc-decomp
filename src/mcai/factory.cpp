// The file name is in the exe. For the names see opponentfactory.h.
#include "mcai/opponentfactory.h"

// 0x004BF2C0
aiOpponentFactory::aiOpponentFactory(const char *name, int index, aiOpponent *opponent) : vehFactory(name)
{
	Index = index;
	Opponent = opponent;
}
