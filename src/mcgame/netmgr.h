// The class name and WaitForSync are in the messages of the exe or in the community list. The other names are ours. Only what the rest of the game uses is declared: mcNetManagerDerived has 125 virtual functions.
#ifndef MCGAME_NETMGR_H
#define MCGAME_NETMGR_H

#include "net/peermanager.h"

class Vector3;
struct mcCarState;
struct mcEditorRace;
struct mcInputState;
struct mcAmbientsPacket;
struct mcChatPacket;
struct mcCheckpointPacket;
struct mcComplaintPacket;
struct mcCustomRacePacket;
struct mcDropFlagPacket;
struct mcInputPacket;
struct mcPausePacket;
struct mcPickupFlagPacket;
struct mcPickupPacket;
struct mcPlayerAndInputPacket;
struct mcPlayerConfigPacket;
struct mcPlayerDamagePacket;
struct mcPlayerPacket;
struct mcRaceConfigPacket;
struct mcResetFlagPacket;
struct mcReturnFlagPacket;
struct mcShootPlayerPacket;
struct mcStatePacket;
struct mcSwapAndTriggerPacket;
struct mcSwapFlagPacket;
struct mcTeamRequestPacket;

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
	int GetNumComplaints();                              // 0x00539C20
	void AddComplaint(int player) { Complaints |= 1 << player; }

	int Unknown00[3];
	int Ping;                                            // +0x0C, goes to the list of games
	int Unknown10[8];
	const mcNetSettings *Settings;                       // +0x30
	unsigned int Complaints;                             // +0x34, a bit for each player who has complained
};

class mcNetManager : public netPeerManager {
public:
	enum { PHASE_LOADING_GAME = 3, PHASE_READY = 5 };    // the first is from a message, the second is our name

	static mcNetManager *Create();
	static void Destroy();

	// What kinds of cars a player who joins has unlocked: GetJoinFlags. Our names.
	enum { HAS_LA_CAR = 0x2, HAS_PARIS_CAR = 0x4, HAS_TOKYO_CAR = 0x8, HAS_BIKE = 0x20, HAS_COP_CAR = 0x40 };
	// Why the host sends the settings of the race. Our names. 1 leaves the car of the receiver as it is.
	enum { CONFIG_ALL = 0, CONFIG_CHANGED = 1, CONFIG_START = 5 };

	mcNetManager(unsigned short port, int maxSendBuffers);	// 0x00537380
	virtual ~mcNetManager();                             // 0x00534A70
	virtual void Reset();
	virtual void PhaseStarted(int phase);
	virtual void PhaseGone(int phase);
	virtual int GetJoinFlags() { return 0; }
	virtual void ReceivePacket(netPacket *packet, int peer);
	virtual void PeerJoined(int peer);
	virtual void PeerLeft(int peer, int reason, const wchar_t *name, bool wasHost);
	virtual void Update();
	virtual void UpdateTraffic();
	virtual void SetPeerName(int peer, const wchar_t *name);

	virtual void VirtualCC();
	virtual void SearchHosts();                          // +0xD0, asks for the games in the local network. Our name.
	virtual void VirtualD4();
	virtual void VirtualD8();
	virtual void DisplayMessage(const char *text, int player, const char *name) {}	// +0xDC
	virtual void VirtualE0();
	virtual void VirtualE4();
	virtual void VirtualE8();
	virtual void VirtualEC();
	virtual void VirtualF0();
	virtual void VirtualF4();
	virtual void VirtualF8();
	virtual void VirtualFC();
	virtual void ShutdownNat();                          // +0x100
	virtual void SendRaceConfig(int reason, int mask);   // +0x104, before a phase starts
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
	virtual void SendStartCountdown();                   // +0x140
	virtual void SendStopCountdown();                    // +0x144
	virtual void SendPause();                            // +0x148
	virtual void SendResume();                           // +0x14C
	virtual void Virtual150();
	virtual void Virtual154();
	virtual void SendRaceState(int state);               // +0x158, from the host to everyone

	virtual void SendTeamRequest();                      // +0x15C, this player wants to change his team
	virtual void SendPlayerConfig(int car, int paint, int what);	// +0x160, of this machine; what is one of mcPlayerConfigPacket. Our name.
	virtual void Virtual164();
	virtual void Virtual168();
	virtual void Virtual16C();
	virtual void Virtual170();
	virtual void AddFlagPoints(int points, int raceType) {}	// +0x174, a guess
	virtual void AddHookmanPoints(int points);           // +0x178, for a race against a hookman, a guess
	virtual void AddRacePoints(int points);              // +0x17C, for the other races, a guess

	// For ReceivePacket. Here they are all empty. HandleInput, HandlePlayer, HandleCheckpoint and most others are named in the messages.
	virtual void HandleInput(mcInputPacket *packet, int peer) {}	// +0x180
	virtual void HandlePlayer(mcPlayerPacket *packet, int peer) {}
	virtual void HandlePlayerAndInput(mcPlayerAndInputPacket *packet, int peer) {}
	virtual void HandleRaceConfig(mcRaceConfigPacket *packet, int peer) {}
	virtual void HandlePause(mcPausePacket *packet, int peer) {}	// +0x190
	virtual void HandleResume(mcPausePacket *packet, int peer) {}
	virtual void HandleComplaint(mcComplaintPacket *packet, int peer) {}
	virtual void HandleGameState(mcStatePacket *packet, int peer) {}
	virtual void HandleRaceState(mcStatePacket *packet, int peer) {}	// +0x1A0
	virtual void HandleCheckpoint(mcCheckpointPacket *packet, int peer) {}
	virtual void HandleResetFlag(mcResetFlagPacket *packet, int peer) {}
	virtual void HandlePickupFlag(mcPickupFlagPacket *packet, int peer) {}
	virtual void HandleReturnFlag(mcReturnFlagPacket *packet, int peer) {}	// +0x1B0
	virtual void HandleDropFlag(mcDropFlagPacket *packet, int peer) {}
	virtual void HandleSwapFlag(mcSwapFlagPacket *packet, int peer) {}
	virtual void HandleShootPlayer(mcShootPlayerPacket *packet, int peer) {}
	virtual void HandleSwapAndTriggerPickup(mcSwapAndTriggerPacket *packet, int peer) {}	// +0x1C0
	virtual void HandlePlayerConfig(mcPlayerConfigPacket *packet, int peer) {}
	virtual void HandleTeamRequest(mcTeamRequestPacket *packet, int peer) {}
	virtual void HandleAmbients(mcAmbientsPacket *packet, int peer) {}
	virtual void HandleHeartbeat(netPacket *packet, int peer);	// +0x1D0
	virtual void HandlePlayerDamage(mcPlayerDamagePacket *packet, int peer) {}
	virtual void HandlePickup(mcPickupPacket *packet, int peer) {}
	virtual void HandleChat(mcChatPacket *packet, int peer) {}
	virtual void Virtual1E0(netPacket *packet, int peer) {}
	virtual void HandleCustomRace(mcCustomRacePacket *packet, int peer) {}
	virtual void HandleStartCountdown(netPacket *packet, int peer) {}
	virtual void HandleStopCountdown(netPacket *packet, int peer) {}
	virtual void UpdateSendInterval() {}                 // +0x1F0

	void WaitForSync(int phase);

	// Our names.
	enum { CONNECTION_NONE = 1, CONNECTION_OK, CONNECTION_PENDING, CONNECTION_ERROR };
	bool IsNatDone();                                    // 0x00534DF0, every player can be reached
	const netAddress &GetPeerAddress(int peer);          // 0x005360D0
	int GetConnection(int peer);                         // 0x00536100

	static int TeamRequest;                              // 0x006C2C4C, the number of the last MCNET_TEAM_REQUEST from here

	int UnknownC0;
	mcNetPlayer Players[8];                              // +0xC4
	int Unknown284;
	unsigned int Clock;                                  // +0x288, goes into the packets
	int Unknown28C[5];
	bool GameSpyReady;                                   // +0x2A0, a guess
	bool Unknown2A1;                                     // +0x2A1, true for the host of a LAN game
	int Unknown2A4[17];
	bool PointsDone;                                     // +0x2E8, no points for this race any more
	bool LoadingScreenAnimates;                          // +0x2E9
};

// The same object: the second one owns it, a guess.
extern mcNetManager *NETMGR;
extern mcNetManager *NetManagerOwner;                    // 0x006C2BB4

extern int SendInterval;                                 // 0x00663044, in milliseconds. Our name.

#endif
