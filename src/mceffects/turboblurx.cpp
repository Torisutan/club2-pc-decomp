// The blur of a view when the car is fast: the last frame once more, a bit larger. The file name is in the exe; the names are ours.
#include "mceffects/turboblurx.h"

mcTurboBlur *mcTurboBlur::Instance;
bool AlwaysTurboBlur;

// 0x00512F00
mcTurboBlur::mcTurboBlur()
{
	Unknown20 = 0.9f;
	Amounts[0] = 0.0f;
	Unknown24 = 0;
}

// LINK merged what follows with functions of other files.
// 0x005C3560
mcTurboBlur::~mcTurboBlur()
{
}
