// What an opponent or a cop does now. The names of the states are what their GetName returns; the class names follow aiStateRace and
// aiStateDrive, which are in the messages of the exe. The other names are ours. Only what other files use is declared.
#ifndef MCAI_STATE_H
#define MCAI_STATE_H

#include "mcai/steersphere.h"
#include "vector/vector3.h"

class aiBrain;
class aiPathGraph;
class aiSteerSource;
class aiSteerSourceChase;
class aiSteerSourceGraph;
struct aiRoad;
struct aiShortcut;

// The place where a car is, and up to three that it drives through next.
class aiSteerSpheres {
public:
	enum { MaxNext = 3 };

	aiSteerSpheres();                                    // 0x004B33B0

	void Clear() { HasLast = false; NumNext = 0; }

	bool HasLast;                                        // +0x00
	aiSteerSphere Last;                                  // +0x04, the one that it has passed
	unsigned short NumNext;                              // +0x20
	aiSteerSphere Next[MaxNext];                         // +0x24
};

class aiState {
public:
	aiState(aiBrain *brain);                             // 0x004C2AA0
	virtual ~aiState();                                  // 0x004C1590

	virtual void Restart() {}
	virtual void Enter();                                // 0x004C2AC0, clears AtEnd
	virtual void Exit() {}
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed) = 0;
	virtual bool GetSpheres(aiSteerSpheres &spheres, float &speed) { return false; }	// 0x004BB0E0
	virtual const char *GetName() { return "None"; }     // 0x004BAEA0
	virtual bool IgnoresObstacles() { return false; }
	virtual bool IsOver() { return false; }              // back to the state before it

	aiBrain *Brain;                                      // +0x04
	char AtEnd;                                          // +0x08, of the way
	int Param;                                           // +0x0C
};

class aiStateIdle : public aiState {
public:
	aiStateIdle(aiBrain *brain);                         // 0x004C2A00

	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual const char *GetName();
};

// The base of the states that follow roads.
class aiStateSteer : public aiState {
public:
	enum { MaxSpheres = 3 };

	aiStateSteer(aiBrain *brain);                        // 0x004C2C20
	virtual ~aiStateSteer();                             // 0x004C2AD0

	virtual void Update();                               // 0x004C2CF0

	void Clear(bool resetSource);                        // 0x004C2AF0
	void Start(bool resetSource);                        // 0x004C2CC0, and takes the first spheres

	aiSteerSource *Source;                               // +0x10
	int NumSpheres;                                      // +0x14
	aiSteerSphere Spheres[MaxSpheres];                   // +0x18
	bool HasLast;                                        // +0x6C
	aiSteerSphere Last;                                  // +0x70
	int Unknown8C;
	float Unknown90;                                     // +0x90, -1
	bool Unknown94;
	Vector3 Unknown98;
};

class aiStateDrive : public aiStateSteer {
public:
	aiStateDrive(aiBrain *brain);                        // 0x004BAE40
	virtual ~aiStateDrive();                             // 0x004BAEB0

	virtual void Restart();
	virtual void Enter();
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual bool GetSpheres(aiSteerSpheres &spheres, float &speed);
	void Rewind();                                       // 0x004BAED0, to where the car is now
	void SetPathGraph(aiPathGraph *pathGraph);           // 0x004BAF00

	aiSteerSourceGraph *GraphSource;                     // +0xA4, the same as Source
	bool Unknown0A8;                                     // +0xA8, a hookman who drives around has false
};

class aiStateRace : public aiStateDrive {
public:
	aiStateRace(aiBrain *brain);                         // 0x004C2650

	float Unknown0AC;
	int Teleports;                                       // +0xB0, how often the car was put back on its route
};

class aiStateShortcut : public aiState {
public:
	aiStateShortcut(aiBrain *brain, aiShortcut *shortcut);	// 0x004C1280

	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	void FUN_004c11f0();                                 // to its end, a guess

	aiShortcut *Shortcut;                                // +0x10
	int Point;                                           // +0x14
};

class aiStatePatrol : public aiState {
public:
	enum { NoRail = 0xffff };

	aiStatePatrol(aiBrain *brain);                       // 0x004C1DB0

	virtual void Enter();                                // 0x004C1DE0
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual const char *GetName();                       // 0x004C1DD0
	virtual bool IgnoresObstacles() { return true; }     // 0x004BB570
	virtual bool Update();                               // 0x004C2540

	unsigned short Rail;                                 // +0x10, where the car drives, or NoRail
};

class aiStatePatrolRoute : public aiStatePatrol {
public:
	aiStatePatrolRoute(aiBrain *brain);                  // 0x004BB550

	virtual void Enter();
	virtual const char *GetName();
	virtual bool Update();
	bool GetTarget(Vector3 &position);                   // 0x004BB230, the next intersection
};

class aiStateChase : public aiStateSteer {
public:
	aiStateChase(aiBrain *brain);                        // 0x004BA6F0
	virtual ~aiStateChase();                             // 0x004BA770

	virtual void Enter();
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	virtual bool GetSpheres(aiSteerSpheres &spheres, float &speed);
	virtual const char *GetName();
	void FUN_004ba790(bool on);
	void FUN_004ba7b0(bool on);
	void SetRoads(aiRoad *from, aiRoad *to);             // 0x004BA7D0
	void UpdateRoads();                                  // 0x004BA7F0

	aiSteerSourceChase *ChaseSource;                     // +0xA4, the same as Source
	aiRoad *From;                                        // +0xA8
	aiRoad *To;                                          // +0xAC
};

class aiStateAttack : public aiState {
public:
	// Of Param
	enum {
		COP_RAM = 0x1,                               // guesses from here on, except those that race files name
		RAM = 0x2,
		NUDGE = 0x4,
		FISHTAIL = 0x8,
		BLOCK = 0x10,
		NOT_FIRST = 0x20,                            // another cop attacks already
		FIRST = 0x40,
		OTHER_SIDE = 0x80,
		ALONGSIDE = 0x100
	};

	aiStateAttack(aiBrain *brain);                       // 0x004C1550

	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);

	bool Unknown10;                                      // +0x10
	int Unknown14;
};

class aiStateBlock : public aiState {
public:
	aiStateBlock(aiBrain *brain);                        // 0x004C1520

	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
};

class aiStateAvoidSST : public aiState {
public:
	aiStateAvoidSST(aiBrain *brain);                     // 0x004C13A0

	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);

	int Unknown10;
};

#endif
