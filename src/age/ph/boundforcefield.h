// The names are ours, except the members that the file format gives (forcecoef, stopradius, radiusrate, minforceradius, fadefactor,
// direction and forcetype). Only what other files use is declared.
#ifndef PH_BOUNDFORCEFIELD_H
#define PH_BOUNDFORCEFIELD_H

#include "ph/bound.h"

// A sphere that pushes away what is in it, and that can grow. Its type is UNKNOWN14.
class phBoundForceField : public phBound {
public:
	phBoundForceField();                                 // 0x005A3540
	virtual ~phBoundForceField();                        // 0x005A2330

	virtual void UpdateExtents();                        // 0x005A22C0

	void Grow(float radius, float stopRadius, float radiusRate);	// 0x005A2350
	void Start(float radius);                            // 0x005A35A0
	bool Update();                                       // 0x005A2380, returns whether it ended
	bool IsActive() const { return Active; }
	void SetPosition(const Vector3 &position) { Position = position; UpdateExtents(); }

	bool Active;                         // +0x4C
	Vector3 Position;                    // +0x50
	float ForceCoef;                     // +0x5C
	float StopRadius;                    // +0x60
	float RadiusRate;                    // +0x64
	float MinForceRadius;                // +0x68
	bool IsGrowing;                      // +0x6C
	float Duration;                      // +0x70
	float TimeLeft;                      // +0x74
	float FadeFactor;                    // +0x78
	Vector3 Direction;                   // +0x7C
	bool HasDirection;                   // +0x88
	int ForceType;                       // +0x8C
};

#endif
