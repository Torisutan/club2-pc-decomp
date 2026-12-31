// The file name is level.cpp, the folder is in a message of cullable.h. The class name and the other names are ours. Only what other
// files use is declared.
#ifndef MCLEVEL_LEVEL_H
#define MCLEVEL_LEVEL_H

#include "data/base.h"
#include "mclevel/skyhat.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

// A part of the city.
struct mcHood {
	const char *Name;                                    // +0x00
	int NumParts;                                        // +0x04, a guess
	int Unknown08[3];
};

struct mcLightType {
	char Unknown00[0x1C];
	Vector4 Color;                                       // +0x1C
	float Intensity;                                     // +0x2C, a guess
};

// A light that stands in the city.
struct mcLight {
	Vector3 Position;                                    // +0x00
	char Unknown0C[0x10];
	mcLightType *Type;                                   // +0x1C
};

class mcEnvMap;
class mcPVS;

class mcLevel : public datBase {
public:
	mcLevel();
	virtual ~mcLevel();

	void Load(const char *city);                         // 0x00518910
	void Reset();
	void Update();
	void SetFrameRate(int rate);
	void DrawView(const Matrix34 &camera);               // 0x00517C60
	bool FUN_00518000();
	void FindLights(const Vector3 &position, mcLight **lights, int count);	// 0x00519040

	Vector4 FUN_00519330(int count, const Vector3 &position);	// from the nearest lights and the ambient light, a guess
	Vector4 GetLight(const Vector3 &position, float, int);	// 0x005198F0, from the lights around there, a guess

	void LoadCpvs();
	void FreeCpvs();
	void LoadConditions();
	void FreeConditions();

	const char *Name;                                    // +0x004, of the city
	char Unknown008[0x100];
	char PropFolder[0x100];                              // +0x108, a guess
	int NumHoods;                                        // +0x208
	mcHood *Hoods;                                       // +0x20C
	mcPVS *Pvs;                                          // +0x210
	char Unknown214[0x54];
	float LightIntensity;                                // +0x268, a guess
	float LightRadius;                                   // +0x26C, a guess
	char Unknown270[0x38];
	Vector4 Ambient;                                     // +0x2A8, a guess
	char Unknown2B8[0x24];
	mcSkyhat Skyhat;                                     // +0x2DC
	char Unknown3BC[0x18];
	int View;                                            // +0x3D4, the one that is drawn now
	char Unknown3D8[0x2C];
	Vector3 Min;                                         // +0x404
	Vector3 Max;                                         // +0x410
	int Unknown41C[5];
	mcEnvMap *EnvMap;                                    // +0x430
};

extern mcLevel *LEVEL;

#endif
