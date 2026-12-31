// The code is between mcshadow.cpp and turboblurx.cpp. The names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_CARREFLECTION_H
#define MCEFFECTS_CARREFLECTION_H

#include "mcgame/mcdata.h"

class gfxTexture;

// The reflections on the cars. Everything that is drawn between Begin and End gets them.
class mcCarReflection {
public:
	static void Begin(int mode);                         // 0x00512BE0
	static void FUN_00511e20();                          // before a view is drawn
	static void End();                                   // 0x00512440

	static gfxTexture *CarTextures[mcRaceConfig::MaxPlayers];
};

#endif
