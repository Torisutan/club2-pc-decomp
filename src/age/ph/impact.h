#ifndef PH_IMPACT_H
#define PH_IMPACT_H

#include "ph/collider.h"

// A point where two objects touch. The name and those of the members are ours.
struct phImpactContact {
	enum { EDGE_EDGE, POINT_FACE, FACE_POINT }; // what touches what

	int Type;                            // +0x00
	int IndexA;                          // +0x04, a vertex, edge or polygon of the bounds
	int IndexB;                          // +0x08
	int PartA;                           // +0x0C
	int PartB;                           // +0x10
	Vector3 PositionA;                   // +0x14
	Vector3 PositionB;                   // +0x20
	Vector3 Normal;                      // +0x2C, points at A
	float Depth;                         // +0x38
	float Friction;                      // +0x3C
	float Elasticity;                    // +0x40
	bool IsForce;                        // +0x44, whether Impulse is a force
	Vector3 Impulse;                     // +0x48
	Vector3 PushA;                       // +0x54
	Vector3 PushB;                       // +0x60
	phInst *Inst;                        // +0x6C, instance A if phImpact::InstA is not set
};

// All points where two objects touch. phImpact is in OpenMM2, code/midtown2/ph/phimpact.h (GPL-3.0), the members are ours. The
// object with the higher bound type is A.
class phImpact {
public:
	enum { MaxContacts = 64 };

	void Init(phCollider *a, phCollider *b);
	void Init(phCollider *a, phInst *b, phBound *boundB);
	void Init(phInst *a, phBound *boundA, phInst *b, phBound *boundB);
	phInst *SetColliderA(phCollider *collider);
	phInst *SetColliderB(phCollider *collider);
	void SetInstA(phInst *inst, phBound *bound);
	void SetInstB(phInst *inst, phBound *bound);
	void SetCollider(phCollider *collider);
	void ReplaceInst(phCollider *collider, const phInst *inst);
	void ReplaceCollider(const phCollider *collider, phInst *inst);

	void Reset();
	bool FindContacts();
	void SetContactInsts();
	void SetMaterials();
	void ApplyImpulses();
	float GetMass() const;
	void GetVelocities(int index, Vector3 &velocityA, Vector3 &velocityB) const;
	void GetDisplacement(int index, Vector3 &displacement) const;
	void GetInvMassMatrix(int index, Matrix34 &matrix, int pushIndex) const;
	void GetTurn(Vector3 &turn, const phCollider *collider) const;
	void GetImpulse(int index, const phInst *inst, Vector3 &impulse) const;
	void FUN_0059ff70(Vector3 &position) const;	// the average position of the contacts
	Vector3 GetTotalImpulse(const phInst *inst) const;	// 0x005A0550, our name
	phCollider *GetCollider(const phInst *inst) const;	// 0x0059FAC0, our name
	phInst *GetInstA(int index) const;
	phMaterial *GetMaterialA(int index) const;
	phMaterial *GetMaterialB(int index) const;
	phBound *GetBoundA(int index) const;

	int NumContacts;                     // +0x0000
	int NumOldContacts;                  // +0x0004
	bool Unknown08;                      // +0x0008
	bool Unknown09;                      // +0x0009
	bool AreBothActive;                  // +0x000A
	phImpactContact Contacts[MaxContacts]; // +0x000C
	float Tolerance;                     // +0x1C0C
	Matrix34 Gradient;                   // +0x1C10
	const Matrix34 *MatrixA;             // +0x1C40
	const Matrix34 *MatrixB;             // +0x1C44
	Matrix34 LastMatrixA;                // +0x1C48
	Matrix34 LastMatrixB;                // +0x1C78
	phBound *BoundA;                     // +0x1CA8
	phBound *BoundB;                     // +0x1CAC
	phCollider *ColliderA;               // +0x1CB0, 0 if the object is not active
	phCollider *ColliderB;               // +0x1CB4
	phInst *InstB;                       // +0x1CB8
	phInst *InstA;                       // +0x1CBC

private:
	void SetBoundA(phBound *bound);
	void SetBoundB(phBound *bound);
	void ScaleImpulse(phImpactContact &contact, float speed, float maxSpeed) const;
};

#endif
