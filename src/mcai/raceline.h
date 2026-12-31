// aiRaceLine is in the messages of the exe, the other names are ours. Only what other files use is declared.
#ifndef MCAI_RACELINE_H
#define MCAI_RACELINE_H

#include "mcai/drivegoal.h"
#include "mcai/steersphere.h"

class mcCar;

// The best way through the next places that an opponent drives through.
class aiRaceLine {
public:
	aiRaceLine();                                        // 0x004B7780

	bool IsValid() const { return Valid; }
	void Clear();                                        // 0x004B5260
	void GetGoal(aiDriveGoal &goal);                     // 0x004B5570
	// The place next to go through, and the ways from the last place to it (vp) and from it to the one after (vn), with their directions.
	void FUN_004b77c0(const Vector3 &position, const Vector3 &direction, float speed, float handbrakeEarlyTime, const Vector2 &vp,
		const Vector2 &up, float lastRadius, int lastType, const aiSteerPlace &place, int type, const Vector2 &vn,
		const Vector2 &un, float nextRadius, int nextType, bool hasLast, bool hasNext, float height, mcCar *car);
	void FUN_004b5300(const Vector2 &vn, const Vector2 &un, float radius, int type);	// the place after those
	void FUN_004b5610();
	bool FUN_004b71d0();
	void FUN_004b73f0();                                 // the next places are almost in a line, a guess
	void FUN_004b74e0();
	void FUN_004b99e0();
	void FUN_004b53b0(Vector3 &position, const Vector3 &from);	// a point on it, a guess
	float GetDistance(const Vector3 &position);          // 0x004B7A00, "DistanceFromSegment"
	bool FUN_004b7b00(Vector3 &direction, const Vector3 &position);	// from the position back to the line, a guess

	bool Valid;                                          // +0x000
	int Unknown004[32];
	Vector3 Position;                                    // +0x084
	int Unknown090[91];
};

#endif
