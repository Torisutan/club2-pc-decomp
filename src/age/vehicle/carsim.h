#ifndef VEHICLE_CARSIM_H
#define VEHICLE_CARSIM_H

#include "vector/matrix34.h"

class phBound;

// The class name is from the exe, the member names are ours. The placeholders keep the virtual functions in place.
class phArchetype {
public:
	virtual ~phArchetype();
	virtual void Virtual04();
	virtual void Virtual08();
	virtual void Virtual0C();
	virtual void Virtual10();
	virtual void Virtual14();
	virtual void Virtual18();
	virtual void Virtual1C();
	virtual void Virtual20();
	virtual void Virtual24();
	virtual void Virtual28();
	virtual float GetGravityScale();

	int Unknown04;
	phBound *Bound;
};

class phInst {
public:
	virtual ~phInst();
	virtual void Virtual04();
	virtual void Virtual08();
	virtual void GetLocalVelocity(const Vector3 &position, Vector3 &velocity);

	phArchetype *Archetype;
	unsigned short LevelIndex;
	char Unknown0A[6];
	Matrix34 Matrix;
};

// The class name is from the Midtown Madness 2 linker map, the member names are ours.
class phInertialCS {
public:
	virtual ~phInertialCS();
	virtual void Virtual04();
	virtual void Virtual08();
	virtual void Virtual0C();
	virtual void Virtual10();
	virtual void Virtual14();
	virtual void Virtual18();
	virtual void Virtual1C();
	virtual void Push(const Vector3 &push, const Vector3 &turn, int part);
	virtual void Virtual24();
	virtual void GetLocalVelocity(const Vector3 &position, Vector3 &velocity, int part);

	float GetMass() const { return Mass; }
	void AddRollAcceleration(float acceleration) { Torque.AddScaled(Matrix.c, AngInertia.z * acceleration); }
	void ApplyForce(const Vector3 &force, const Vector3 &position);
	void ApplyContactForce(const Vector3 &force, const Vector3 &position, const Matrix34 &gradient, const Vector3 &offset);
	float GetStoppingImpulse(const Vector3 &normal, float speed, const Vector3 &position);
	void GetLocalFilteredVelocity(const Vector3 &position, Vector3 &velocity);

	float Mass;
	char Unknown08[4];
	Vector3 AngInertia;
	char Unknown18[0x34];
	Matrix34 Matrix;
	char Unknown7C[0x18];
	Vector3 Force;
	Vector3 Torque;
};

class phCollider {
public:
	void *Unknown00;
	phInst *Inst;
	char Unknown08[8];
	phInertialCS *InertialCS;
};

class vehEngine;

class vehCarSim {
public:
	const Matrix34 &GetMatrix() const { return Collider->Inst->Matrix; }
	phInst *GetInst() const { return Collider->Inst; }

	char Unknown00[0x14];
	vehEngine *Engine;
	char Unknown18[0x44];
	float Unknown5C;
	Vector3 CenterOffset;
	phCollider *Collider;
};

#endif
