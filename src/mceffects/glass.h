// The file name is glass.cpp. The names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_GLASS_H
#define MCEFFECTS_GLASS_H

class mcBanger;

// The panes of glass that can break.
class mcGlassMgr {
public:
	mcGlassMgr();

	void Destroy();
	void Add(mcBanger *banger);                          // 0x00511A00
	void InitLights();                                   // 0x00511A40, a guess
	void Draw();                                         // 0x00511A60

	void *First;                                         // +0x00
};

extern mcGlassMgr *GLASSMGR;

inline mcGlassMgr::mcGlassMgr()
{
	First = 0;
	GLASSMGR = this;
}

#endif
