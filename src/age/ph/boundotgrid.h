// The file name is boundotgrid.cpp; the class name is in its style, the other names are ours. Only what other files use is declared.
#ifndef PH_BOUNDOTGRID_H
#define PH_BOUNDOTGRID_H

#include "ph/bound.h"

// A grid of octrees: the ground of a city.
class phBoundOTGrid : public phBound {
public:
	enum { GRID = 11 };

	phBound *GetBound(int x, int z) const;               // 0x005A4700

	float CellSize;                                      // +0x4C, a guess
	int Unknown50;
	int MinX;                                            // +0x54
	int MaxX;                                            // +0x58
	int Width;                                           // +0x5C
	int MinZ;                                            // +0x60
	int MaxZ;                                            // +0x64
};

#endif
