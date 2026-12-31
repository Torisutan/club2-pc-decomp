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

	Matrix34 Matrix;                                     // +0x00
	float Height;                                        // +0x30
	float Radius;                                        // +0x34
	float Unknown38;                                     // +0x38
	mcCheckpointMarker *Next;                            // +0x3C, 0 for the last one
	int Unknown40[30];
	mcCheckpoint *Checkpoint;                            // +0xB8
	int UnknownBC[12];
};

void FUN_00493290();                                         // clears a part of the frame buffer, before the markers

void LoadCheckpointModels();
void FreeCheckpointModels();

#endif
