// The file name is railnetwork.cpp. aiRailNetwork and aiRouter are in the messages of the exe; the other names are ours. Only what
// other files use is declared.
#ifndef MCAI_RAILNETWORK_H
#define MCAI_RAILNETWORK_H

#include "data/base.h"
#include "vector/vector2.h"
#include "vector/vector3.h"

class FeedRoadManager;
class Matrix34;
class phInst;

// A length in steps of 0.1. Our name.
struct aiShortLength {
	float Get() const { return Value * 0.1f; }
	void Set(float length) { Value = length * 10.0f; }
	float Add(float length) { Value += (short)(length * 10.0f); return Get(); }

	short Value;
};

// A piece of a rail, from one node to another. A road has several of them, one after the other and side by side.
struct aiRail {
	enum { FLAG_FLAT = 2, FLAG_SIDEWALK = 8, FLAG_80 = 0x80 };	// flat is a guess, the other one is for people, not for cars

	unsigned short StartNode;                            // +0x00
	unsigned short EndNode;                              // +0x02
	short Unknown04;
	aiShortLength Occupied;                                      // +0x06, times 10, how much of the length the people on it take, a guess
	short Length;                                        // +0x08, times 10
	short Width;                                         // +0x0A, times 10
	unsigned short Left;                                 // +0x0C, the rails beside it, 0xffff for none, a guess
	unsigned short Right;                                // +0x0E
	unsigned short Road;                                 // +0x10
	unsigned char Flags;                                 // +0x12
};

struct aiRailNode {
	enum { FLAG_WAIT = 1, FLAG_MARKED = 8 };	// the first: people wait here to cross the street, a guess

	Vector3 Position;                                    // +0x00
	Vector3 Direction;                                   // +0x0C
	unsigned short FirstRail;                            // +0x18
	unsigned char NumRails;                              // +0x1A
	unsigned char Flags;                                 // +0x1B
};

struct aiRoadPoint {
	Vector3 Position;                                    // +0x00
	int Unknown0C;
};

// A road or an intersection.
struct aiRoad {
	bool IsNode() const { return Type == TYPE_INTERSECTION || Type == TYPE_FREEWAY; }

	enum { TYPE_ROAD, TYPE_INTERSECTION, TYPE_FREEWAY = 3, TYPE_RAILROAD };

	enum { FLAG_VISITED = 1, FLAG_CLOSED = 2, FLAG_4 = 4 };	// a guess

	bool HasRails() const;                               // 0x00500290
	void SetFlag(int flag);                              // 0x00500500
	void ClearFlag(int flag);                            // 0x00500530
	void SetTrafficDensity(float density);               // 0x005002D0
	int FindLongestRail();                               // 0x004FFDC0, 0xffff without one
	int FUN_004fff90(const Vector3 &position, Vector3 &from, Vector3 &to, float &distance);	// the piece of the middle line that is near
	int FUN_00500580(const Vector3 &position);           // on which part of the road, 1 or 2 is where cars do not belong, a guess

	const char *Name;                                    // +0x00
	unsigned char Unknown04;
	unsigned char Type;                                  // +0x05
	unsigned char Flags;                                 // +0x06
	unsigned char NumNeighbors;                          // +0x07
	unsigned char NumRails;                              // +0x08
	Vector2 Center;                                      // +0x0C, x and z
	Vector2 Direction;                                   // +0x14
	float LeftRadius;                                    // +0x1C
	float RightRadius;                                   // +0x20
	float TrafficDensity;                                // +0x24
	int Unknown28[2];
	float PedestrianDensity;                             // +0x30
	unsigned short *Rails;                               // +0x34
	unsigned short *Neighbors;                           // +0x38
	unsigned short NumPoints;                            // +0x3C, a guess
	aiRoadPoint *Points;                                 // +0x40
	int Unknown44;
};

// Something at an intersection.
struct aiUnknown44 {
	void FUN_004fd4d0(Matrix34 &matrix, int index);      // where a part of it is

	char Unknown00[0x44];
	unsigned char Flags;                                 // +0x44
	char Unknown45[0xF];
};

// Which of them belong together: the control of the traffic lights of an intersection. StartRoundRobin and StartCrossTraffic are named
// after the messages of the triggers.
struct aiUnknown4C {
	enum { MaxLights = 5 };	// a guess

	void StartRoundRobin(float time, int light, int);    // 0x00502370
	void StartCrossTraffic(float time, int light, int);  // 0x00502400

	short Count;                                         // +0x00
	unsigned short *Indices;                             // +0x04, in Unknown44
	char Unknown08[0x16];
	unsigned short Intersection;                         // +0x1E
	short Unknown20;                                     // +0x20, -1 if there is no cross traffic
	short CrossTraffic[MaxLights];                       // +0x22, for each light
};

// Something that moves on the roads. It is in the list of the piece of the grid where it is.
class aiObstacle {
public:
	aiObstacle();                                        // 0x004FCCD0
	virtual ~aiObstacle();                               // 0x004FCCF0

	virtual const Matrix34 &GetObstacleMatrix() = 0;
	virtual const Vector3 &GetVelocity() = 0;
	virtual float GetSize(Vector2 &size) = 0;
	virtual phInst *Virtual10() { return 0; }
	virtual int Virtual14() = 0;

	// If a car that drives this way comes closer than the margin. Gets the time until then too, from 0 to 1. A guess.
	bool FUN_004fcd00(const Vector3 &from, const Vector3 &direction, float distance, const Vector3 &velocity, float margin, float *time);
	// The corners after this time, as someone sees them who drives in this direction: near left, far left, near right, far right.
	void FUN_004fcfb0(float time, const Vector3 &direction, float margin, Vector3 &nearLeft, Vector3 &farLeft, Vector3 &nearRight, Vector3 &farRight);

	short Cell;                                          // +0x04, -1 in no list
	aiObstacle *Previous;                                // +0x08
	aiObstacle *Next;                                    // +0x0C
};

// The things on the road, by where they are.
class aiObstacleGrid {
public:
	void Remove(aiObstacle *obstacle);                   // 0x004FB9A0
	unsigned short GetCell(const Vector3 &position);     // 0x004FBA10, 0xffff outside
	void GetNeighbors(unsigned short cell, aiObstacle **lists);	// 0x004FB380, the lists of the cell and those around it, 9
	aiObstacle *GetFirst(unsigned short cell);           // 0x004FB360
	void Update(aiObstacle *obstacle);                   // 0x004FBA30, moves it to another list if it has to
	void FUN_004fb740(unsigned short cell, const Vector3 &direction, aiObstacle **lists);	// the lists around a car, up to 9
	void Draw();                                         // empty
	void FUN_004fba90();                                 // walks through all lists and does nothing
};

class aiRouter {
public:
	float FindDistance(const aiRail *rail, const Vector3 &position); // 0x005006C0
	unsigned short FindRail(const Vector3 &position, float maxDist); // 0x004FF440, 0xffff without one
	// The first roads of the way from a place, or from one road, to another road. 0xffff without one. Our names.
	bool FindFirstRoads(const Vector3 &position, unsigned short to, unsigned short &first, unsigned short &second, unsigned short &third);	// 0x004FF890
	bool FindFirstRoads(const Vector3 &position, const Vector3 &direction, unsigned short to, unsigned short &first, unsigned short &second,
		unsigned short &third);                              // 0x004FF8F0
	bool FindNextRoads(unsigned short from, unsigned short to, unsigned short &first, unsigned short &second);	// 0x004FF170
	unsigned short FindNextRoad(unsigned short from, unsigned short to);	// 0x004FF110
	unsigned short FindRoad(const Vector3 &position, int, int, float maxDist);	// 0x004FF6B0, 0xffff without one. Our name.
	bool FindNodes(const Vector3 &from, const Vector3 &to, unsigned short *nodes);	// 0x00500CB0, the way between two places, with 0xffff at the end. Our name.
	bool FindNextRail(unsigned short from, const Vector3 &position, unsigned short *rail);	// 0x00500610, the way to the position, a guess
	unsigned short RunningOnRail(const Vector3 &position, float maxDist);	// 0x004FF2E0, a railroad near the position, a guess
	int FindRoads(const Vector3 &position, unsigned short *roads, int maxRoads);	// 0x00500820, returns how many. Our name.

	Vector3 Min;                                         // +0x00, the corner of the map
};

// The roads of a city, as the traffic sees them.
class aiRailNetwork : public datBase {
public:
	aiRailNetwork();
	virtual ~aiRailNetwork();

	static aiRailNetwork *Get();                         // our name

	bool Load(const char *city, bool overrides, bool);   // 0x004FCC90
	void LoadTrafficControls();
	void Update();
	void Reset();
	void Draw();                                         // empty

	void FUN_004fa7a0();                                 // after a change of the densities
	void FUN_004fa7e0(int unknown);                      // 5 in a network game, else 4; calls the one above

	aiRoad *GetRoad(int index);                          // 0x004F9E80
	aiUnknown44 *FUN_004f9e90(int index);                // of Unknown44
	aiUnknown4C *FUN_004f9ea0(int index);                // of Unknown4C
	aiRailNode *GetNode(int index) { return &Nodes[index]; }
	aiRail *GetRail(int index) { return &Rails[index]; }
	aiRouter *GetRouter() { return Router; }
	aiRail *GetRails(int node, unsigned short &count);   // 0x004F9EB0
	aiRoad *FUN_004fa4c0(const aiRoad *road, const Vector3 &position, const aiRoad *other);	// the nearest neighbor, a guess
	bool FUN_004fa360(const aiRoad *from, const aiRoad *to, int *index);	// if they are connected, a guess
	void GetPosition(const aiRail *rail, float part, Vector3 &position);	// 0x004FAA80
	void GetFlatPosition(const aiRail *rail, float part, Vector3 &position);	// 0x004FAB50, without the height, a guess
	int FindRail(const Vector3 &position);               // 0x004F9EE0, less than 0 without one
	float FUN_004faca0(int rail, const Vector3 &position);	// the part of the rail that is the nearest one, 0 to 1
	void FUN_004fabf0(const aiRail *rail, float part, Vector3 &direction);	// where it goes there
	float FUN_004fa0f0(int rail, const Vector3 &position);
	void SetNumPlayers(int count);                       // 0x004FBAC0
	void SetPlayer(int index, const Matrix34 &matrix, float speed);      // 0x004FBB20

	int GetIndex(const aiRoad *road) const	// not inlined at 0x004AAA80
	{
		int index = road - Roads;
		return index >= 0 && index < NumRoads ? index : 0xffff;
	}
	unsigned short GetIndex(const aiRailNode *node) const
	{
		int index = node - Nodes;
		return index >= 0 && index < NumNodes ? index : 0xffff;
	}
	int GetIndex(const aiRail *rail) const	// not inlined at 0x004E59F0
	{
		int index = rail - Rails;
		return index >= 0 && index < NumRails ? index : 0xffff;
	}

	enum { FLAG_LEFT_LANES = 1 };                        // which side of the street the cars are on, a guess

	char Unknown04[0x20];
	unsigned char Flags;                                 // +0x24
	char Unknown25[3];
	short NumRoads;                                      // +0x28
	aiRoad *Roads;                                       // +0x2C
	short NumNodes;                                      // +0x30
	aiRailNode *Nodes;                                   // +0x34
	short NumRails;                                      // +0x38
	aiRail *Rails;                                       // +0x3C
	int Unknown40;
	aiUnknown44 *Unknown44;                              // +0x44
	int Unknown48;
	aiUnknown4C *Unknown4C;                              // +0x4C
	short *Unknown50;                                    // +0x50, the index in Unknown4C for each road, 0xff for none
	int Unknown54;
	aiObstacleGrid *Obstacles;                           // +0x58
	aiRouter *Router;                                    // +0x5C
	FeedRoadManager *FeedRoads;                          // +0x60
	int Unknown64[3];
};

extern aiRailNetwork *RAILNETWORK;

inline aiRailNetwork *aiRailNetwork::Get() { return RAILNETWORK; }
extern bool Unknown0069C7D4;                             // true from the countdown on

#endif
