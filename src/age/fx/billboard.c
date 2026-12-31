#include "fx/billboard.h"
#include "gfx/vgl.h"

// 0x0057BF20
void fxBeginBillboards(int count)
{
	vglBegin(gfxTriangles, count * 6);
}

// Rounds a value that is not too large for a short: after the addition the last bits of the float are the whole number.
// 0x0057BF40
int fxRoundToShort(float value)
{
	value += 12582912.0f;
	return *(short *)&value;
}

// 0x0057C1F0
void fxEndBillboards()
{
	vglEnd();
}
