#ifndef PH_ARCHMGR_H
#define PH_ARCHMGR_H

#include "vector/vector3.h"

class phArchetype;

// The member names are ours.
class phBound {
public:
	virtual ~phBound();

	int Type;
	Vector3 Min;
	Vector3 Max;
};

// Only GetArchetype is a known name.
class phArchetypeMgr {
public:
	static phArchetypeMgr *CreateInstance(int size);
	static phArchetypeMgr *GetInstance() { return Instance ? Instance : CreateInstance(400); }

	phArchetype *GetArchetype(const char *name, bool load, phBound *bound, int type);

private:
	static phArchetypeMgr *Instance;
};

#endif
