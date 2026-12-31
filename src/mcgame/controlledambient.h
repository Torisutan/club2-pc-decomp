// ControlledAmbient and the names of the ways are in the race files, the other names are ours, and so is the name of the file.
#ifndef MCGAME_CONTROLLEDAMBIENT_H
#define MCGAME_CONTROLLEDAMBIENT_H

#include "atl/array.h"
#include "vector/vector3.h"

class datBaseTokenizer;

// A car of the traffic that a race brings with it, and the way it drives.
// copheli.cpp has a subclass (vtable 0x00643324) for the helicopter.
class mcControlledAmbient {
public:
	enum { PATH_START_TO_END, PATH_LOOP, PATH_TO_AND_FRO };

	mcControlledAmbient();
	virtual ~mcControlledAmbient();

	// The compiler puts overloads in the table in reverse order.
	virtual void Load(datBaseTokenizer &tokenizer);
	virtual void Load(datBaseTokenizer &tokenizer, const char *name, const char *nodesName);
	virtual void LoadProperties(datBaseTokenizer &tokenizer);

	int LoadPathType(datBaseTokenizer &tokenizer);
	void LoadPath(datBaseTokenizer &tokenizer);
	float GetSpeed(int node);
	float GetHeightOffset(int node);

	Vector3 Position;                                    // +0x04
	Vector3 Direction;                                   // +0x10
	char Model[100];                                     // +0x1C, a guess
	bool Unknown80;
	bool Unknown81;
	bool Unknown82;
	bool SameSpeed;                                      // +0x83, Speed for the whole way
	bool Unknown84;
	float Speed;                                         // +0x88
	bool Unknown8C;
	atArray<float> HeightOffsets;                        // +0x90, these four are for the nodes of the way
	atArray<float> Speeds;                               // +0x98
	atArray<Vector3> Positions;                          // +0xA0
	atArray<Vector3> Directions;                         // +0xA8
	int PathType;                                        // +0xB0
};

#endif
