// The file name is mcspotlight.cpp. The names are ours: mcSpotlight is the class with the settings. Only what other files use is declared.
#ifndef MCEFFECTS_MCSPOTLIGHT_H
#define MCEFFECTS_MCSPOTLIGHT_H

#include "vector/matrix34.h"

class gfxModel;
class mcSpotlight;

// The beam of a headlight or of the police helicopter.
class mcSpotlightBeam {
public:
	mcSpotlightBeam();                                   // 0x0050B040
	~mcSpotlightBeam();                                  // 0x0050B120

	void Init(float width, float length, int, int, const char *texture);	// 0x0050B150
	void ResetLayers();                                  // 0x0050B190, to 4
	void Add(const Matrix34 &matrix, int order);         // 0x0050B1A0, to the beams that are drawn

	mcSpotlight *Settings;                               // +0x000
	int Unknown004;
	bool Unknown008;                                     // +0x008
	gfxModel *Model;                                     // +0x00C, the beam deletes it
	Matrix34 Matrix;                                     // +0x010
	int Order;                                           // +0x040
	int Unknown044[49];
	float Width;                                         // +0x108
	float Length;                                        // +0x10C
	int Layers;                                          // +0x110, how often the beam is drawn, each time weaker
	char Unknown114[0x10];
	bool HighBeam;                                       // +0x124
	mcSpotlightBeam *Next;                               // +0x128
};

#endif
