// phBoundTerrainOctree is in messages of the exe, phBoundTerrain and phBoundTerrainLocal are in Midtown Madness 2, where they were
// other classes. Only what boundloader.cpp needs is declared: the overrides are still missing, so none of these can be used elsewhere.
#ifndef PH_BOUNDTERRAIN_H
#define PH_BOUNDTERRAIN_H

#include "ph/bound.h"

// Our name.
class phBoundTerrain : public phBoundGeometry {
public:
	phBoundTerrain();                                    // 0x005C6750
	virtual ~phBoundTerrain();                           // 0x005C67D0

private:
	int Unknown8C[(0xDC - 0x8C) / 4];
};

// Our name.
class phBoundTerrain6 : public phBoundTerrain {
public:
	phBoundTerrain6();                                   // 0x005C5500
};

class phBoundTerrainOctree : public phBoundGeometry {
public:
	phBoundTerrainOctree();                              // 0x005C3510
	phBoundTerrainOctree(datResource &resource);         // 0x005C5490
	virtual ~phBoundTerrainOctree();                     // 0x005C3540

private:
	int Unknown8C[(0xA4 - 0x8C) / 4];
};

// Our name.
class phBoundTerrainOctree8 : public phBoundTerrainOctree {
public:
	phBoundTerrainOctree8();                             // 0x005C3490
	phBoundTerrainOctree8(datResource &resource);        // 0x005C34B0
};

#endif
