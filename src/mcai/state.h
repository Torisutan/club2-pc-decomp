// What an opponent or a cop does now. The names of the states are what their GetName returns; the class names follow aiStateRace and
// aiStateDrive, which are in the messages of the exe. The other names are ours. Only what other files use is declared.
#ifndef MCAI_STATE_H
#define MCAI_STATE_H

#include "mcai/steersphere.h"
#include "vector/vector3.h"

class aiBrain;
class aiPathGraph;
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
	virtual void Enter() {}
	virtual void Exit() {}
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed) = 0;
	virtual bool GetSpheres(aiSteerSpheres &spheres, float &speed);
	virtual const char *GetName();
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
	aiStateSteer(aiBrain *brain);                        // 0x004C2C20

	int Unknown10[37];
};

class aiStateDrive : public aiStateSteer {
public:
	aiStateDrive(aiBrain *brain);                        // 0x004BAE40

	virtual void Restart();
	virtual void Enter();
	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	void SetPathGraph(aiPathGraph *pathGraph);           // 0x004BAF00

	void *Unknown0A4;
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
	aiStatePatrol(aiBrain *brain);                       // 0x004C1DB0

	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);

	unsigned short Unknown10;                            // +0x10, 0xffff for none
};

class aiStatePatrolRoute : public aiStatePatrol {
public:
	aiStatePatrolRoute(aiBrain *brain);                  // 0x004BB550

	bool GetTarget(Vector3 &position);                   // 0x004BB230, the next intersection
};

class aiStateChase : public aiStateSteer {
public:
	aiStateChase(aiBrain *brain);                        // 0x004BA6F0

	virtual bool GetGoal(Vector3 &position, Vector3 &direction, float &speed);
	void FUN_004ba790(bool on);
	void SetRoads(aiRoad *from, aiRoad *to);             // 0x004BA7D0

	void *Unknown0A4;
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
