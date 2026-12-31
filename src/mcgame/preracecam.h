// mcPreRaceCam is in the messages of the exe, the other names are ours. The file name is not known. Only what other files use is declared.
#ifndef MCGAME_PRERACECAM_H
#define MCGAME_PRERACECAM_H

#include "atl/array.h"
#include "cam/carcs.h"
#include "cranimation/frame.h"
#include "vector/vector4.h"

class crAnimation;

// A piece of the way of the camera.
class mcPreRaceCamAnim {
public:
	mcPreRaceCamAnim() { Unknown08 = 0; Transform = false; Animation = 0; }
	virtual ~mcPreRaceCamAnim() { Release(); }

	void Release();                                      // 0x00497160

	crAnimation *Animation;                              // +0x04
	int Unknown08;
	bool Transform;                                      // +0x0C
	crAnimFrame Frame;                                   // +0x10
	int Unknown18;
};

// A camera that flies over the city before the race.
class mcPreRaceCam : public camCarCS {
public:
	mcPreRaceCam();                                      // 0x00497760
	~mcPreRaceCam();                                     // 0x004977F0

	virtual void Reset() {}
	virtual void Update();                               // 0x00496E60

	void Release();                                      // 0x00497190
	void Start();                                        // 0x00497210
	void Skip();                                         // 0x00497900
	void FUN_004974a0();                                 // the next step of the flight
	bool IsDone() const;                                 // 0x004970B0
	float GetLength() const;                             // 0x00497610, in seconds
	void SetPosDir(const Vector3 &position, const Vector3 &direction);	// 0x004970C0
	void SetNumAnimations(int count);                    // 0x00497840
	void AddAnimation(const char *name, bool transform); // 0x00497860

	Matrix34 Unknown104;
	Vector4 Unknown134;
	int State;                                           // +0x144, 1 while it flies, 2 at the end
	atArray<mcPreRaceCamAnim> Animations;                // +0x148
};

#endif
