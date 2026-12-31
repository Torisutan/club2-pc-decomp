// The file name is checkpoint.c. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CHECKPOINT_H
#define MCGAME_CHECKPOINT_H

#include "vector/matrix34.h"

struct mcCheckpoint;

// What the players see of a checkpoint.
class mcCheckpointMarker {
public:
	mcCheckpointMarker();                                // 0x00494C60
	~mcCheckpointMarker();                               // empty, merged with others at 0x005C3560

	void SetPosition(const Vector3 &position) { Matrix.Identity(); Matrix.d.Set(position); FUN_00495040(); }
	void FUN_00495040();                                 // finds the ground
	void Draw(int player);                               // 0x004932F0
	void Reset();                                        // 0x004920C0
	void Update();                                       // 0x00492180
	void SetState(int player, int state) { State[player] = state; StateTime[player] = 0.0f; }

	// What a player sees of it. Hit is followed by hidden, appearing by shown.
	enum { STATE_SHOWN, STATE_HIT, STATE_APPEARING, STATE_HIDDEN };

	Matrix34 Matrix;                                     // +0x00
	float Height;                                        // +0x30
	float Radius;                                        // +0x34
	float Unknown38;                                     // +0x38
	mcCheckpointMarker *Next;                            // +0x3C, 0 for the last one
	int Unknown40[14];
	int State[8];                                        // +0x78, for each player
	float StateTime[8];                                  // +0x98, 0 to 1
	mcCheckpoint *Checkpoint;                            // +0xB8
	int UnknownBC[12];
};

void FUN_00493290();                                         // clears a part of the frame buffer, before the markers

// The light over a goal. flag: it is one to pick up. ctf: of the race for the flag. Our names.
void DrawGoal(const Vector3 &position, float height, float radius, bool flag, bool ctf);	// 0x004922F0

void LoadCheckpointModels();
void FreeCheckpointModels();

#endif
