// The class name and WaitForSync are in the messages of the exe or in the community list. The other names are ours. Only what the rest of the game uses is declared: mcNetManagerDerived has 125 virtual functions.
#ifndef MCGAME_NETMGR_H
#define MCGAME_NETMGR_H

#include "net/peermanager.h"

class Vector3;
struct mcCarState;
struct mcEditorRace;
struct mcInputState;

// How far the car of another player may be from what its machine says. Between the two limits the car goes a part of the way. The part
// is a polynomial of the error. All names are ours.
struct mcNetCorrection {
	float GetPart(float error) const { return (error * Quadratic + Linear) * error + Constant; }

	bool Smooth;                                         // +0x00
	bool Snap;                                           // +0x01
	float SnapLimit;                                     // +0x04
	float SmoothLimit;                                   // +0x08
	float Constant;                                      // +0x0C
	float Linear;                                        // +0x10
	float Quadratic;                                     // +0x14
};

struct mcNetSettings {
	int Unknown00[3];
	mcNetCorrection Position;                            // +0x0C
	mcNetCorrection Velocity;                            // +0x24
	bool SmoothRotation;                                 // +0x3C
	bool SnapRotation;                                   // +0x3D
	float RotationSmoothLimit;                           // +0x40, an angle
	float RotationSnapLimit;                             // +0x44
	float RotationConstant;                              // +0x48
	float RotationLinear;                                // +0x4C
	float RotationQuadratic;                             // +0x50
};

struct mcNetPlayer {
	int Unknown00[11];
	const mcNetSettings *Settings;                       // +0x2C
	int Unknown30[2];
};

class mcNetManager : public netPeerManager {
public:
	enum { PHASE_LOADING_GAME = 3, PHASE_READY = 5 };    // the first is from a message, the second is our name

	static mcNetManager *Create();
	static void Destroy();

	virtual void VirtualCC();
	virtual void VirtualD0();
	virtual void VirtualD4();
	virtual void VirtualD8();
	virtual void VirtualDC();
	virtual void VirtualE0();
	virtual void VirtualE4();
	virtual void VirtualE8();
	virtual void VirtualEC();
	virtual void VirtualF0();
	virtual void VirtualF4();
	virtual void VirtualF8();
	virtual void VirtualFC();
	virtual void Virtual100();
	virtual void Virtual104(int, int);                   // before a phase starts
	virtual void SendCarState(int player, const mcCarState &state, const mcInputState &input);	// +0x108
	virtual void SendCheckpoint(int player, int checkpoint, float time);	// +0x10C
	virtual void SendResetFlag(int route, float time);   // +0x110, these five are for the bomb of Detonate as well
	virtual void SendPickupFlag(int player, float time); // +0x114
	virtual void SendReturnFlag(int player, float holdTime, float time, bool delivered);	// +0x118
	virtual void SendDropFlag(int player, const Vector3 &position, float time);	// +0x11C
	virtual void SendSwapFlag(int from, int to, float holdTime, float time);	// +0x120
	virtual void Virtual124();
	virtual void Virtual128();
	virtual void Virtual12C();
	virtual void Virtual130();
	virtual void Virtual134();
	virtual void SendChat(int length, int player, const char *text);	// +0x138, player -1 for all
	virtual void SendEditorRace(const mcEditorRace *race);	// +0x13C
	virtual void Virtual140();
	virtual void Virtual144();
	virtual void SendPause();                            // +0x148
	virtual void SendResume();                           // +0x14C
	virtual void Virtual150();
	virtual void Virtual154();
	virtual void SendRaceState(int state);               // +0x158, from the host to everyone

	virtual void Virtual15C();
	virtual void Virtual160();
	virtual void Virtual164();
	virtual void Virtual168();
	virtual void Virtual16C();
	virtual void Virtual170();
	virtual void Virtual174();
	virtual void AddHookmanPoints(int points);           // +0x178, for a race against a hookman, a guess
	virtual void AddRacePoints(int points);              // +0x17C, for the other races, a guess

	void WaitForSync(int phase);

	int UnknownC0[2];
	mcNetPlayer Players[8];                              // +0xC8
	char Unknown288[0x60];
	bool PointsDone;                                     // +0x2E8, no points for this race any more
	bool LoadingScreenAnimates;                          // +0x2E9
};

extern mcNetManager *NETMGR;

#endif
