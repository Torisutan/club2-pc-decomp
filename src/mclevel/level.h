// The file name is level.cpp, the folder is in a message of cullable.h. The class name and the other names are ours. Only what other
// files use is declared.
#ifndef MCLEVEL_LEVEL_H
#define MCLEVEL_LEVEL_H

#include "data/base.h"
#include "vector/vector3.h"

// A part of the city.
struct mcHood {
	const char *Name;                                    // +0x00
	int NumParts;                                        // +0x04, a guess
	int Unknown08[3];
};

class mcLevel : public datBase {
public:
	mcLevel();
	virtual ~mcLevel();

	void Load(const char *city);                         // 0x00518910
	void Reset();
	void Update();
	void SetFrameRate(int rate);

	void LoadCpvs();
	void FreeCpvs();
	void LoadConditions();
	void FreeConditions();

	const char *Name;                                    // +0x004, of the city
	char Unknown008[0x200];
	int NumHoods;                                        // +0x208
	mcHood *Hoods;                                       // +0x20C
	char Unknown210[0x1C4];
	int View;                                            // +0x3D4, the one that is drawn now
	char Unknown3D8[0x2C];
	Vector3 Min;                                         // +0x404
	Vector3 Max;                                         // +0x410
	int Unknown41C[6];
};

extern mcLevel *LEVEL;

#endif
