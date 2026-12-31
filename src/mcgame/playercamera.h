// The file name is playercamera.c. The names are ours. Only what other files use is declared.
#ifndef MCGAME_PLAYERCAMERA_H
#define MCGAME_PLAYERCAMERA_H

#include "cam/basecs.h"
#include "cam/viewcs.h"

class mcPlayer;

// The cameras of a player, and which of them is used.
class mcPlayerCamera {
public:
	mcPlayerCamera(int index, mcPlayer *player, const char *carName);	// 0x0046D0F0
	virtual ~mcPlayerCamera();                           // 0x0046DE70

	void UpdateCar();                                    // 0x0046CCA0, what the state of the car means for the camera
	void Update();                                       // 0x0046CE60
	void UpdatePaused();                                 // 0x0046CF10
	void SetPreRaceCamera(camBaseCS *camera);            // 0x0046D0C0
	void SetView();                                      // 0x0046D0B0
	void Reset();                                        // 0x0046D7D0
	void UpdateInput();                                  // 0x0046D820

	void FUN_0046cf20(int type, float time);             // moves to the camera that the player has chosen, types as in camViewCS::NewCam

	const Matrix34 &GetMatrix() const { return View->Current->Camera; }

	mcPlayer *Player;                                    // +0x04
	gfxViewport *Viewport;                               // +0x08
	camViewCS *View;                                     // +0x0C
	int Unknown10;
	camBaseCS *PreRaceCamera;                            // +0x14
	int Unknown18[10];
	bool Unknown40;                                      // +0x40
	int Index;                                           // +0x44
};

#endif
