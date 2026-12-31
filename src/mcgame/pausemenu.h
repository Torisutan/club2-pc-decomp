// The file name is pausemenu.cpp; the other names are ours.
#ifndef MCGAME_PAUSEMENU_H
#define MCGAME_PAUSEMENU_H

#include "data/base.h"

class mcReplayPanel;

class mcPauseMenu : public datBase {
public:
	static void Create();
	static void Destroy();

	void Open(const char *title);
	bool IsOpen();
	void Reset();

	char Unknown04[0x48];
	mcReplayPanel *ReplayPanel;                          // +0x4C
	int Unknown50;                                       // +0x50
	mcReplayPanel *Unknown54;                            // +0x54, a panel of the same kind
};

extern mcPauseMenu *PAUSEMENU;

class mcReplayPanel {
public:
	char Unknown00[0x487];
	bool Unknown487;                                     // +0x487
};

#endif
