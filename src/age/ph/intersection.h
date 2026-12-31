#ifndef PH_INTERSECTION_H
#define PH_INTERSECTION_H

#include "vector/vector3.h"

class Matrix34;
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
	void Set(const Vector3 &position, const Vector3 &normal, float distance, float depth, int index, bool isFront, unsigned short part);
	void Transform(const Matrix34 &matrix);

	phInst *Inst;
	Vector3 Position;
	Vector3 Normal;
	float Distance; // 0 at the start of the segment, 1 at its end
	float Depth; // of the end of the segment under the surface
	int Index; // of the polygon
	bool IsFront; // hit from the front
	unsigned short Part;
};

#endif
