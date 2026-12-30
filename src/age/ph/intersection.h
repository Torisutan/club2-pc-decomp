#ifndef PH_INTERSECTION_H
#define PH_INTERSECTION_H

#include "vector/vector3.h"

class phInst;

// The file name is ours. phSegment is in OpenMM2, code/midtown2/ph/phsegment.h (GPL-3.0), with the same layout.
class phSegment {
public:
	void Set(const Vector3 &start, const Vector3 &end) { StartPos.Set(start); EndPos.Set(end); Flag = 0; }

	int Flag;
	Vector3 StartPos;
	Vector3 EndPos;
};

// The class name is from OpenMM2, the layout is not the one there. The members are named after what vehWheel does with them.
class phIntersection {
public:
	phInst *Inst;
	Vector3 Position;
	Vector3 Normal;
	float Distance; // 0 at the start of the segment, 1 at its end
	char Unknown20[0xA];
	unsigned short Part;
};

#endif
