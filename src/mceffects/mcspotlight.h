// The file name is mcspotlight.cpp. The names are ours: mcSpotlight is the class with the settings. Only what other files use is declared.
#ifndef MCEFFECTS_MCSPOTLIGHT_H
#define MCEFFECTS_MCSPOTLIGHT_H

class mcSpotlight;

// The beam of a headlight or of the police helicopter.
class mcSpotlightBeam {
public:
	void ResetLayers();                                  // 0x0050B190, to 4

	mcSpotlight *Settings;                               // +0x000
	char Unknown004[0x10C];
	int Layers;                                          // +0x110, how often the beam is drawn, each time weaker
	char Unknown114[0x10];
	bool HighBeam;                                       // +0x124
	mcSpotlightBeam *Next;                               // +0x128
};

#endif
