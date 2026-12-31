// "AvoidSST" is what GetName returns. The file name and the other names are ours.
#include "mcai/state.h"

// 0x004C13A0
aiStateAvoidSST::aiStateAvoidSST(aiBrain *brain) : aiState(brain)
{
}

// 0x004C13C0
const char *aiStateAvoidSST::GetName()
{
	return "AvoidSST";
}

// 0x004C13D0
void aiStateAvoidSST::Enter()
{
	First = true;
}
