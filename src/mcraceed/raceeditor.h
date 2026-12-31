// Names are ours, except the file name.
#ifndef MCRACEED_RACEEDITOR_H
#define MCRACEED_RACEEDITOR_H

#include "data/base.h"
#include "vector/vector3.h"

class aiPathGraph;
struct mcCheckpoint;

// A place where a checkpoint can be.
struct mcRacePoint {
	bool DifferentHeight;                                // +0x00, for mcCheckpoint
	bool Placed;                                         // +0x01, has its own position, not the one of an intersection
	int Unknown04[2];
	Vector3 Position;                                    // +0x0C
	short Unknown18;
	short Checkpoint;                                    // +0x1A, the number of the checkpoint that is here, a guess
	int Time;                                            // +0x1C, for mcCheckpoint
	int Intersection;                                    // +0x20
	int Unknown24[5];
};

class mcRaceEditor : public datBase {
public:
	static mcRaceEditor *Create();
	static void Destroy();
	static mcRaceEditor *Get();

	void Init();
	void Update();
	void Draw();

	void FUN_004140c0();                                 // makes the points
	int FUN_0040dfe0(int checkpoint);                    // the index of its point, or -1
	void FUN_0040e3d0(mcCheckpoint *checkpoint, int index);	// fills it in
	aiPathGraph *FUN_00412b70(int &count);               // the way through all checkpoints, for an opponent. count: of the points, 0 before

	char Unknown004[0x294];
	int NumOpponents;                                    // +0x298
	int NumLaps;                                         // +0x29C
	int Unknown2A0;
	int OpponentCars[8];                                 // +0x2A4
	char Unknown2C4[0x38];
	mcRacePoint *Points;                                 // +0x2FC
	char Unknown300[0x1F0];
};

void FUN_0040e270();

int FUN_0040beb0();                                      // the number of checkpoints in the race of the editor

extern unsigned char EditorCity;                         // 0x00692EE0

struct mcEditorRace {
	char Name[13];
	char Unknown0D;
	unsigned char TimeOfDay;                             // +0x0E
	unsigned char Weather;                               // +0x0F
	unsigned char RaceType;                              // +0x10
	unsigned char Unknown11[7];
	unsigned char AmbientDensity;                        // +0x18
	unsigned char PedestrianDensity;                     // +0x19
	unsigned short Unknown1A[0x62];
};

extern mcEditorRace EditorRace;                          // 0x00692EE8, the one that is open
extern unsigned char EditorRaceIndex;                    // 0x006956DA, its place in EditorRaces, or 255

void SelectEditorRace(unsigned char index);              // 0x0040BF50, copies it from EditorRaces
bool IsEditorRaceValid();                                // 0x0040E360, whether the open one can be driven, a guess

// The races of the player, as a save game holds them.
struct mcEditorRaces {
	enum { NumCities = 3, RacesPerCity = 15 };

	unsigned char Cities;                                // NumCities
	unsigned char RaceSize;                              // sizeof(mcEditorRace)
	bool Initialized;
	mcEditorRace Races[NumCities * RacesPerCity];
};

extern mcEditorRaces EditorRaces;

// While there is a race editor.
extern bool RaceEditorOpen;

// Reads the races of the player from their files.
void LoadEditorRaces();

#endif
