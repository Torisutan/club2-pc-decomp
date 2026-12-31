#include "ph/inst.h"
#include "ph/level.h"

// 0x005913E0
phInstBreakable::phInstBreakable()
{
	Unknown42 = 0;
	Unknown44 = 0;
	Unknown48 = 0;
	Unknown4C = 0;
	StartLevelIndex = NoLevelIndex;
}

// 0x00591410
bool phInstBreakable::Virtual24(int, int, int &count)
{
	count = 1;
	return true;
}

// 0x00591420
void phInstBreakable::PutBack(phLevel *level)
{
	level->PutBack(LevelIndex, StartLevelIndex);
}
