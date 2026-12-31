// "Attack" is what GetName returns. The file name and the other names are ours.
#include "mcai/state.h"
#include "data/random.h"

// 0x004C1550
aiStateAttack::aiStateAttack(aiBrain *brain) : aiState(brain)
{
	Over = false;
}

// 0x004C1570
const char *aiStateAttack::GetName()
{
	return "Attack";
}

// 0x004C1580
bool aiStateAttack::IsOver()
{
	return Over;
}

// 0x004C1590
aiStateAttack::~aiStateAttack()
{
}

// 0x004C15A0
void aiStateAttack::Enter()
{
	if (Param & BLOCK)
		Unknown14 = Random.frand(5.0f, 15.0f);
	else
		Unknown14 = 1.0f;
}
