#ifndef PH_INST_H
#define PH_INST_H

#include "data/base.h"
#include "ph/archetype.h"
#include "vector/matrix34.h"

class phCollider;
class phLevel;

// An object in the level. The class name is from the exe, the member names are ours.
class phInst : public datBase {
public:
	enum { NoLevelIndex = 0xffff };

	phInst();
	virtual ~phInst();
	virtual int GetType() const { return 0; }
	virtual const Matrix34 &GetMatrix() const { return Matrix; }
	virtual void GetLocalVelocity(const Vector3 &position, Vector3 &velocity) const;
	virtual bool IsBreakable() const { return false; }
	virtual bool Virtual14(int, int) { return false; }
	virtual bool Virtual18(int, int) { return false; }
	virtual void Activated(phLevel *) {}	// called once it is an active object

	const Vector3 &GetPosition() const { return Matrix.d; }
	void SetArchetype(phArchetype *archetype);
	void SetFlags(unsigned short flags, bool on);
	bool HasOwnMatrix() const;

	phArchetype *Archetype;              // +0x04
	unsigned short LevelIndex;           // +0x08
	unsigned short Flags;                // +0x0A
	char Unknown0C[4];
	Matrix34 Matrix;                     // +0x10
};

// An instance that stands still until something breaks it loose. Our name.
class phInstBreakable : public phInst {
public:
	phInstBreakable();
	virtual int GetType() const { return 1; }
	virtual bool IsBreakable() const { return true; }
	virtual float Virtual20() const { return 1.0f; }
	virtual bool Virtual24(int, int, int &count);
	virtual void PutBack(phLevel *level);

	unsigned short StartLevelIndex;      // +0x40
	unsigned short Unknown42;            // +0x42
	int Unknown44;                       // +0x44
	int Unknown48;                       // +0x48
	int Unknown4C;                       // +0x4C
};

#endif
