// The names are ours. The code is between level.cpp and glows.cpp in the exe.
#ifndef MCLEVEL_LIGHTING_H
#define MCLEVEL_LIGHTING_H

#include "data/fileio.h"
#include "vector/matrix34.h"
#include "vector/vector4.h"

// The light, fog and glow of a city at one time of day.
class mcLighting : public parFileIO {
public:
	mcLighting();

	void Init();                                         // 0x0051A230
	void Free();                                         // 0x0051A350
	void LoadConditions(const char *city, const char *timeOfDay, const char *weather);
	void FreeConditions();
	void DrawGlows();                                    // 0x0051E4C0
	// The light of a small thing on what is near it, a guess.
	void FUN_0051cb30(const Matrix34 &matrix, const Vector4 &color, float, bool, int, int, int, int);
	void DrawBeam(const Matrix34 &matrix, Vector4 color);	// 0x0051C3F0, the light of a helicopter on what it hits, a guess
	void FUN_0051ddd0(float, float, float, float, float, float);

	char Unknown0000C[0x112F8];
};

extern mcLighting *LIGHTING;

#endif
