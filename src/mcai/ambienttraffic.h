// The file name is ambienttraffic.cpp. The class name is in the community list; the other names are ours. Only what other files use is declared.
#ifndef MCAI_AMBIENTTRAFFIC_H
#define MCAI_AMBIENTTRAFFIC_H

#include "atl/array.h"
#include "data/fileio.h"
#include "mcgame/controlledambient.h"

class Vector3;
class aiAmbientVehicle;
class aiAmbientVehicleType;
class aiObstacle;
struct aiRail;
class mcRaceBase;

// The driver of a vehicle that the race brings with it.
class aiRaceVehicle {
public:
	enum { STATE_WAITING = 2, STATE_ACTIVE = 3 };        // a guess

	aiRaceVehicle();                                     // 0x004F5560
	virtual ~aiRaceVehicle();                            // 0x004F5590
	virtual bool Update();                               // 0x004F5710, a guess

	void Init(aiAmbientVehicle *vehicle, const mcControlledAmbient *ambient);	// 0x004F57E0
	void Reset();                                        // 0x004F5790
	void Trigger();                                      // 0x004F5660, lets it start if it waits for a trigger

	aiAmbientVehicle *Vehicle;                           // +0x04
	const mcControlledAmbient *Ambient;                  // +0x08
	int State;                                           // +0x0C
	mcControlledPath Path;                               // +0x10
	bool Unknown28;
};

// Which kinds of vehicles a city has, and how often they are on each kind of road. From a file.
class aiAmbientTable {
public:
	struct Entry {
		unsigned short Count;                            // +0x00, how many vehicles
		char Name[0x66];                                 // +0x04
	};

	aiAmbientTable();                                    // 0x004F5D90
	~aiAmbientTable();                                   // 0x004F5DC0

	void Load(const char *city, const char *name);       // 0x004F5F50
	Entry *GetEntry(int type);                           // 0x004F5A70
	int GetCount();                                      // 0x004F5A80
	float GetWeight(int road, int type);                 // 0x004F5A90
	int Find(const char *name);                          // 0x004F5C30, -1 without one

	int Unknown00[4];
	unsigned char NumRoads;                              // +0x10, a guess
	int Unknown14[2];
	bool Loaded;                                         // +0x1C, a guess
};

// The vehicles that belong to a race.
class aiRaceVehiclePool {
public:
	void Reset() { Next = 0; Unknown04 = 0; Step = 0; }

	void ResetNext();                                    // 0x004E5AC0
	void Init(int count, aiAmbientTable *table, atArray<aiAmbientVehicleType *> *types);	// 0x004E8F20
	void Destroy();                                      // 0x004E7CD0
	aiAmbientVehicleType *GetType(int index);            // 0x004E6510

	int Next;                                            // +0x00
	int Unknown04;
	int Step;                                            // +0x08, how many each frame
	atArray<aiAmbientVehicle> *Vehicles;                 // +0x0C
	atArray<aiAmbientVehicleType *> *Types;              // +0x10
	aiAmbientTable *Table;                               // +0x14
};

class aiAmbientTraffic;

// Where the next vehicles come from.
class aiAmbientCreator {
public:
	enum { MaxRoads = 16 };

	aiAmbientCreator();                                  // 0x004E6500

	bool IsFull();                                       // 0x004E5A20
	void SetNumRoads(unsigned char count);               // 0x004E5A40
	void Reset();                                        // 0x004E5A50
	void SetType(unsigned char road, int type);          // 0x004E5AA0
	void NextPass();                                     // 0x004E5AB0
	void ChooseTypes(aiAmbientTraffic *traffic);         // 0x004E7480

	int Unknown00;
	int Unknown04;
	int NumPasses;                                       // +0x08
	int NumCreated;                                      // +0x0C, a guess
	int Unknown10;
	int Unknown14;
	unsigned char NumRoads;                              // +0x18, kinds of roads
	int Types[MaxRoads];                                 // +0x1C, for each kind of road the one that comes next
	int MaxCreated;                                      // +0x5C, a guess
	int MaxLaneChanges;                                  // +0x60, for each frame
	int NumLaneChanges;                                  // +0x64
};

class aiAmbientTraffic : public parFileIO {
public:
	enum { NumDistances = 3 };

	aiAmbientTraffic();                                  // 0x004E8BA0
	virtual ~aiAmbientTraffic();                         // 0x004E8D60
	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName() { return "tune/traffic"; }

	static void Create();                                // 0x004E9070
	static void Destroy();

	void Load(const char *city, int);
	void Reset();
	void Update();
	void FUN_004e63d0(int unknown);                      // 5 in a network game, else 4

	void FUN_004e63f0(float scale);                      // sets three distances, larger for a smaller field of view
	void FUN_004e72e0();                                 // the normal ones

	void SetNumRaceVehicles(int count);                  // 0x004E90C0
	void AddRaceVehicles(mcRaceBase *race);              // 0x004E9120

	// What the host tells the others. ActivateVehicle returns less than 0, the others false if it cannot be done.
	int ActivateVehicle(int index, int type, unsigned short rail, float position, int variant);	// 0x004E6BD0
	bool SetVehiclePosition(int index, const Vector3 &position);	// 0x004E5C60
	bool SetNextRail(int index, unsigned short rail, unsigned short nextRail); // 0x004E5DB0
	bool ChangeLanes(int index, unsigned short fromRail, unsigned short toRail, float targetT);	// 0x004E5D00
	bool Deactivate(int index);                          // 0x004E72C0
	void NetworkingPostQuit(int peer);                   // 0x004E5B20, named in a message

	// Both let go of the vehicles that belong to a race.
	void FUN_004e7f30();
	void FUN_004e6540();

	int GetVehicleIndex(const aiAmbientVehicle *vehicle);	// named in a message
	int GetDistanceClass(const Vector3 &position);       // from the camera, 0 is near and 3 is far
	int GetPlayerDistanceClass(const Vector3 &position); // from the nearest player
	aiAmbientVehicleType *GetType(int index);
	int GetNumTypes();
	int ChooseType(unsigned char road, int numTypes);    // -1 without one

	void ClearCounts();
	bool ChangeLanes(aiAmbientVehicle *vehicle, unsigned short rail, float part);
	bool Deactivate(aiAmbientVehicle *vehicle);
	void LoadRaceTypes(mcRaceBase *race);
	void DestroyTypes();
	void UpdateRaceVehicles(aiRaceVehiclePool &pool, atArray<aiRaceVehicle> &vehicles);
	void BreakLoose(aiAmbientVehicle *vehicle);
	void MakeWay(aiAmbientVehicle *vehicle, const Vector3 &position, const Vector3 &direction);
	bool IsFree(const aiRail *rail, float part, const aiAmbientVehicleType *type);	// 0x004E5FE0
	void TryToChangeLanes(aiAmbientVehicle *vehicles, int index, const Vector3 &direction, unsigned short rail, float angle, float part);

	bool FindPlace(unsigned short rail, float &part, const aiAmbientVehicleType *type, bool hidden);	// 0x004E6850
	void MakeWayForPlayer();

	// The first obstacle that is near the position, and near the line.
	static aiObstacle *FindObstacle(aiAmbientVehicle *vehicle, const Vector3 &position, const Vector3 &start,
		const Vector3 &direction, float distance, float width);
	static bool FadeIn(unsigned char &alpha);

	atArray<aiRaceVehicle> RaceVehicles;                 // +0x0C
	aiRaceVehiclePool RacePool;                          // +0x14
	bool HasRaceVehicles;                                // +0x2C
	atArray<aiAmbientVehicleType *> Types;               // +0x30
	aiAmbientTable Table;                                // +0x38
	float Spacing;                                       // +0x58, between new vehicles, a guess
	int NumToCreate;                                     // +0x5C, a guess
	int MaxActive[4];                                    // +0x60, by the number of local players, the last ones for other games
	int NumActive;                                       // +0x70
	int Unknown74;
	int Unknown78;
	int Unknown7C;
	char Unknown80;
	bool Unknown81;
	int Unknown84;
	int Unknown88;
	unsigned char Frame;                                 // +0x8C
	bool Unknown8D;
	bool Unknown8E;
	bool Unknown8F;
	float Unknown90;
	aiAmbientCreator Creator;                            // +0x94
	int Counts[NumDistances];                            // +0xFC
	short NumVehicles;                                   // +0x108
	aiAmbientVehicle *Vehicles;                          // +0x10C
	int Unknown110[5];
	float ViewDistances[NumDistances];                   // +0x124, squared
	float PlayerDistances[NumDistances];                 // +0x130, squared
};

extern aiAmbientTraffic *TRAFFIC;

#endif
