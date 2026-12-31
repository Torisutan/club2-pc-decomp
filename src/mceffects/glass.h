// The file name is glass.cpp. The names are ours.
#ifndef MCEFFECTS_GLASS_H
#define MCEFFECTS_GLASS_H

#include "vector/matrix34.h"

class mcBanger;

// A pane of glass that breaks.
class mcGlass {
public:
	mcGlass(const mcBanger *banger);                     // 0x0050F520

	void InitLight();                                    // 0x00511990
	void Draw();                                         // 0x00510BF0

	Matrix34 Matrix;                                     // +0x00
	float Time;                                          // +0x30, a guess
	unsigned int Color;                                  // +0x34, of the light where the banger stands
	int Unknown38[7];
	const mcBanger *Banger;                              // +0x54
	int Unknown58;
	mcGlass *Next;                                       // +0x5C
};

// The panes of glass that can break.
class mcGlassMgr {
public:
	mcGlassMgr();

	void Destroy();                                      // 0x00511B80
	mcGlass *Find(const mcBanger *banger);               // 0x0050F4F0
	void Add(const mcBanger *banger);                    // 0x00511A00
	void InitLights();                                   // 0x00511A40
	void Draw();                                         // 0x00511A60

	mcGlass *First;                                      // +0x00
};

extern mcGlassMgr *GLASSMGR;

inline mcGlassMgr::mcGlassMgr()
{
	First = 0;
	GLASSMGR = this;
}

#endif
