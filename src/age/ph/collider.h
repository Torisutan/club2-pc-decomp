#ifndef PH_COLLIDER_H
#define PH_COLLIDER_H

#include "ph/inst.h"

class phCollider;
class phImpact;
class phSleep;
struct phImpactContact;

// The class names are from the exe and the Midtown Madness 2 linker map, the member names are ours. The placeholders keep the
// virtual functions in place.
class phInertialCS {
public:
	phInertialCS();
	virtual ~phInertialCS();
	virtual void Update(float seconds);
	virtual void Reset();
	virtual void Virtual0C();
	virtual void Freeze();
	virtual void Virtual14();
	virtual void Init(float mass, float invMass, const Vector3 &angInertia, const Vector3 &invAngInertia);
	virtual void ApplyImpulse(const Vector3 &impulse, const Vector3 &position, int part);
	virtual void Push(const Vector3 &push, const Vector3 &turn, int part);
	virtual void Virtual24();
	virtual void GetLocalVelocity(const Vector3 &position, Vector3 &velocity, int part);
	virtual void GetLocalAcceleration(const Vector3 &position, Vector3 &acceleration);
	// GetInvMassMatrix: OpenMM2, code/midtown2/ph/phcolliderbase.h.
	virtual void GetInvMassMatrix(const Vector3 &position, Matrix34 &matrix, bool isA) const;
	virtual void GetInvMassMatrix(const phImpactContact &contact, Matrix34 &matrix, bool isA) const;
	virtual void GetInvMassMatrix(const phImpactContact &contact, const Vector3 &pushPosition, Matrix34 &matrix, bool isA) const;

	void Init(float mass, float x, float y, float z);
	float GetMass() const { return Mass; }
	const Matrix34 &GetMatrix() const { return Matrix; }
	void SetMatrix(const Matrix34 &matrix) { Matrix.Set(matrix); }
	void SetVelocity(const Vector3 &velocity);
	void SetAngVelocity(const Vector3 &velocity);
	void AddForce(const Vector3 &force) { Force.Add(force); }
	void AddAcceleration(const Vector3 &acceleration) { Force.AddScaled(acceleration, Mass); }
	void AddTorque(const Vector3 &torque) { Torque.Add(torque); }
	void AddImpulse(const Vector3 &impulse) { Impulse.Add(impulse); }
	void AddAngImpulse(const Vector3 &impulse) { AngImpulse.Add(impulse); }
	void AddPitchAcceleration(float acceleration) { Torque.AddScaled(Matrix.a, AngInertia.x * acceleration); }
	void AddYawAcceleration(float acceleration) { Torque.AddScaled(Matrix.b, AngInertia.y * acceleration); }
	void AddRollAcceleration(float acceleration) { Torque.AddScaled(Matrix.c, AngInertia.z * acceleration); }
	void ApplyForce(const Vector3 &force, const Vector3 &position);
	void ApplyForce(const Vector3 &force, const Vector3 &position, bool turn);
	void FUN_005952b0(const Vector3 &force, const Vector3 &position); // only adds the force
	void ApplyContactForce(const Vector3 &force, const Vector3 &position, const Matrix34 &gradient, const Vector3 &offset);
	float GetStoppingImpulse(const Vector3 &normal, float speed, const Vector3 &position);
	void GetLocalFilteredVelocity(const Vector3 &position, Vector3 &velocity);
	void FUN_0058fe60(const Vector3 &force, const Vector3 &position); // adds to UnknownAC and UnknownB8
	void FUN_00594780(); // clears all forces and pushes
	void FUN_00594bc0(float invSeconds, Vector3 &torque) const; // the torques, with the impulses as torques for this time
	void FUN_00594c20(float seconds, Vector3 &impulse) const; // the forces for this time, and the impulses
	void GetFilteredVelocity(Vector3 &velocity) const;
	void FUN_00594db0(float time);
	void FUN_00595150(const Vector3 &force, const Vector3 &position, const Matrix34 *gradient, const Vector3 *offset);
	void FUN_00595b70(const Vector3 &position, Vector3 &displacement, int part);

	float Mass;
	float InvMass;
	Vector3 AngInertia;
	Vector3 InvAngInertia;
	float MaxSpeed;
	Vector3 MaxAngSpeed;
	char Unknown34[0xC];
	Vector3 Unknown40; // a velocity
	Matrix34 Matrix;
	Vector3 Velocity;
	Vector3 AngVelocity;
	Vector3 Force;
	Vector3 Torque;
	Vector3 UnknownAC; // a force and a torque that are only for the current sample
	Vector3 UnknownB8;
	bool UnknownC4;
	Vector3 Impulse;
	Vector3 AngImpulse;
	Vector3 LastPush; // how far the collisions moved the object
	Vector3 UnknownEC;
	Vector3 UnknownF8; // like LastPush
	Vector3 Unknown104;
	char Unknown110[0x9C];
};

// Moves an instance through its phInertialCS and knows where it was before.
class phCollider {
public:
	phCollider();
	virtual ~phCollider();
	virtual void Virtual04(); // moves the object, once per frame
	virtual void Virtual08(); // only the pushes
	virtual void Reset();
	virtual void ResetLast();
	virtual void ApplyGravity();
	virtual void ApplyImpulse(const Vector3 &impulse, const Vector3 &position, int part);
	virtual void Impact(const phImpact *impact, int contact, const Vector3 &impulse, const Vector3 &position, int part, const Vector3 *push,
		const phCollider *other);

	const Matrix34 &GetMatrix() const { return *Matrix; }
	void Init(phInst *inst, phInertialCS *inertialCS, phSleep *sleep);
	void SetInst(phInst *inst);
	void InitInertia();
	void UpdateInst();
	void SaveLast();
	void SetLastMatrix(const Matrix34 &matrix) { LastMatrix.Set(matrix); }	// our name
	void FUN_00591890(float seconds);
	void FUN_00591cc0();
	void GetLastMatrix(Matrix34 &matrix, const phCollider *other) const;
	bool ComputeMaxMove();
	void GetSphere(Vector3 &center, float &radius) const;
	void TakeInstVelocity();
	void FUN_00591b20(const Vector3 &position, Vector3 &displacement, int part) const;
	void GetInvMassMatrix(const phImpactContact &contact, Matrix34 &matrix, bool isA) const;
	void GetInvMassMatrix(const phImpactContact &contact, const Vector3 &pushPosition, Matrix34 &matrix, bool isA) const;
	void SetMaxPush(const Vector3 &push, const phCollider *other);
	void ApplyForce(const Vector3 &force, const Vector3 &position, bool turn);
	void ApplyContactForce(const Vector3 &force, const Vector3 &position, const Matrix34 *gradient, int part, const Vector3 *push,
		const phCollider *other);

	phInst *Inst;                        // +0x04
	unsigned short LevelIndex;           // +0x08
	phBound *Bound;                      // +0x0C
	phInertialCS *InertialCS;            // +0x10
	Matrix34 *Matrix;                    // +0x14, that of InertialCS, or of Inst if they differ
	Matrix34 LastMatrix;                 // +0x18
	Vector3 LastVelocity;                // +0x48
	Vector3 LastAngVelocity;             // +0x54
	float MaxMove;                       // +0x60, how far any point of the object can move in one frame
	phSleep *Sleep;                      // +0x64
	float MaxPush2;                      // +0x68
	const phInst *PushInst;              // +0x6C, the instance that gave the longest push
	const phInst *LastPushInst;          // +0x70
	bool IsReset;                        // +0x74
	bool IsSlow;                         // +0x75
	bool Unknown76;                      // +0x76

	static float SlowMove;
};

#endif
