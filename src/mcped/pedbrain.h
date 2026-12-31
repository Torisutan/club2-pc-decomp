// All names are ours. Only what other files use is declared, but for the sizes.
#ifndef MCPED_PEDBRAIN_H
#define MCPED_PEDBRAIN_H

#include <math.h>

class mcPed;
class mcPedModelType;

// Plays the animations of a person.
class mcPedAnimator {
public:
	mcPedAnimator();                                     // 0x00542C30
	~mcPedAnimator();                                    // empty

	void Reset();                                        // 0x005427F0
	void Play(int animation, bool loop, int frame, bool ownMovement);           // 0x00542810
	void Update(mcPedModelType *type);                   // 0x00542840
	void InitSpeeds();                                   // 0x005428F0, a guess

	int GetFrame() const { return floorf(Frame); }

	int Animation;                                       // +0x00
	bool Loop;                                           // +0x04
	char OwnMovement;                                    // +0x05, the mover moves the person, not the animation
	short Finished;                                      // +0x06, or began again
	float Speed;                                         // +0x08, in frames per update
	float Frame;                                         // +0x0C
};

// Decides what a person does.
class mcPedBrain {
public:
	enum { STATE_RAGDOLL = 7, STATE_LYING = 8, STATE_START = 14 };	// as in mcControlledPed; the first two are guesses

	mcPedBrain();                                        // 0x00546520
	~mcPedBrain();                                       // empty

	void Reset();                                        // 0x005453C0
	void Init(mcPed *ped);                               // 0x00545400
	void Update();                                       // 0x005468A0
	void FUN_00545410();                                 // once the ragdoll is on the ground
	void FUN_00545c50();                                 // once the ragdoll lies still

	mcPed *Ped;                                          // +0x00
	int Unknown04[2];
	int State;                                           // +0x0C
	int NextState;                                       // +0x10, a guess
	int Unknown14[12];
};

#endif
