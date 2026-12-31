// The file name is pausemenu.cpp; the other names are ours.
#ifndef MCGAME_PAUSEMENU_H
#define MCGAME_PAUSEMENU_H

#include "data/base.h"

class mcPopup;

class mcPauseMenu : public datBase {
public:
	static void Create();
	static void Destroy();

	void Open(const char *title);                        // while a replay runs
	void OpenPause(int player);
	void Close();
	void CloseAllBut(mcPopup *popup);                    // 0x0047DEC0, popup may be 0
	int GetPlayer();                                     // who paused the game, or -1
	bool IsOpen();
	void Reset();
	void FUN_0047cf80();                                 // shows the huds of the players again, a guess

	bool RaceWon;                                        // +0x04
	int Unknown08[17];
	mcPopup *Popup;                                      // +0x4C, the menu itself
	mcPopup *Unknown50;                                  // +0x50
	mcPopup *Unknown54;                                  // +0x54
	mcPopup *Unknown58;                                  // +0x58
	int Unknown5C;
	bool Unknown60;                                      // +0x60, the pause button does nothing while the game is paused
	bool Unknown61[2];
	bool CanResume;                                      // +0x63, with the pause button
	int Unknown64[32];
	char UnlockedCar;                                    // +0xE4, the first car that the race unlocked, or 0
};

extern mcPauseMenu *PAUSEMENU;

#endif
