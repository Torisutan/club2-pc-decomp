// The file name is railnetwork.cpp. aiRailNetwork and aiRouter are in the messages of the exe; the other names are ours. Only what
// other files use is declared.
#ifndef MCAI_RAILNETWORK_H
#define MCAI_RAILNETWORK_H

#include "data/base.h"
#include "vector/vector2.h"
#include "vector/vector3.h"

class Matrix34;

// A piece of a rail, from one node to another. A road has several of them, one after the other and side by side.
struct aiRail {
	enum { FLAG_IGNORE = 8 };	// a guess

	unsigned short StartNode;                            // +0x00
	unsigned short EndNode;                              // +0x02
	int Unknown04;
	short Length;                                        // +0x08, times 10
	int Unknown0C;
	unsigned short Road;                                 // +0x10
	unsigned char Flags;                                 // +0x12
};

struct aiRailNode {
	enum { FLAG_MARKED = 8 };

	Vector3 Position;                                    // +0x00
	Vector3 Direction;                                   // +0x0C
	unsigned short FirstRail;                            // +0x18
	unsigned char NumRails;                              // +0x1A
	unsigned char Flags;                                 // +0x1B
};

// A road or an intersection.
struct aiRoad {
	bool IsNode() const { return Type == TYPE_INTERSECTION || Type == TYPE_FREEWAY; }

	enum { TYPE_ROAD, TYPE_INTERSECTION, TYPE_FREEWAY = 3 };

	enum { FLAG_VISITED = 1, FLAG_CLOSED = 2, FLAG_4 = 4 };	// a guess

	bool HasRails() const;                               // 0x00500290
	void SetFlag(int flag);                              // 0x00500500
	void ClearFlag(int flag);                            // 0x00500530
	void SetTrafficDensity(float density);               // 0x005002D0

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
	int Unknown3C[3];
};

// Something that moves on the roads. It is in the list of the piece of the grid where it is.
class aiObstacle {
public:
	aiObstacle();                                        // 0x004FCCD0
	virtual ~aiObstacle();                               // 0x004FCCF0

	virtual const Matrix34 &GetObstacleMatrix() = 0;
	virtual const Vector3 &GetVelocity() = 0;
	virtual float GetSize(Vector2 &size) = 0;
	virtual int Virtual10() { return 0; }
	virtual int Virtual14() = 0;

	short Cell;                                          // +0x04, -1 in no list
	aiObstacle *Previous;                                // +0x08
	aiObstacle *Next;                                    // +0x0C
};

// The things on the road, by where they are.
class aiObstacleGrid {
public:
	void Remove(aiObstacle *obstacle);                   // 0x004FB9A0
	void Update(aiObstacle *obstacle);                   // 0x004FBA30, moves it to another list if it has to
	void Draw();                                         // empty
	void FUN_004fba90();                                 // walks through all lists and does nothing
};

class aiRouter {
public:
	float FindDistance(const aiRail *rail, const Vector3 &position); // 0x005006C0
};

// The roads of a city, as the traffic sees them.
class aiRailNetwork : public datBase {
public:
	aiRailNetwork();
	virtual ~aiRailNetwork();

	bool Load(const char *city, bool overrides, bool);   // 0x004FCC90
	void LoadTrafficControls();
	void Update();
	void Reset();
	void Draw();                                         // empty

	void FUN_004fa7a0();                                 // after a change of the densities

	aiRoad *GetRoad(int index);                          // 0x004F9E80
	aiRailNode *GetNode(int index) { return &Nodes[index]; }
	aiRail *GetRail(int index) { return &Rails[index]; }
	aiRail *GetRails(int node, unsigned short &count);   // 0x004F9EB0
	bool FUN_004fa360(const aiRoad *from, const aiRoad *to, int *index);	// if they are connected, a guess
	int FindRail(const Vector3 &position);               // 0x004F9EE0, less than 0 without one
	float FUN_004fa0f0(int rail, const Vector3 &position);
	void SetNumPlayers(int count);                       // 0x004FBAC0
	void SetPlayer(int index, const Matrix34 &matrix, float speed);      // 0x004FBB20

	unsigned short GetIndex(const aiRoad *road) const
	{
		int index = road - Roads;
		return index >= 0 && index < NumRoads ? index : 0xffff;
	}
	unsigned short GetIndex(const aiRailNode *node) const
	{
		int index = node - Nodes;
		return index >= 0 && index < NumNodes ? index : 0xffff;
	}

	char Unknown04[0x24];
	short NumRoads;                                      // +0x28
	aiRoad *Roads;                                       // +0x2C
	short NumNodes;                                      // +0x30
	aiRailNode *Nodes;                                   // +0x34
	int Unknown38;
	aiRail *Rails;                                       // +0x3C
	char Unknown40[0x18];
	aiObstacleGrid *Obstacles;                           // +0x58
	aiRouter *Router;                                    // +0x5C
	int Unknown60[4];
};

extern aiRailNetwork *RAILNETWORK;
extern bool Unknown0069C7D4;                             // true from the countdown on

#endif
