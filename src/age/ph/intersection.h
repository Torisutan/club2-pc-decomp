#ifndef PH_INTERSECTION_H
#define PH_INTERSECTION_H

#include "vector/matrix34.h"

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

// Segments that are tested together: they all lie in one sphere. The names are ours.
class phSegmentGroup {
public:
	phSegmentGroup(int count, const phSegment *const *segments, const Vector3 &boundCenter, const Matrix34 *boundMatrix, const Vector3 &center,
		float radius, const Matrix34 &matrix, phIntersection *const *intersections, unsigned short *hits);

	int Count;                           // +0x00
	const phSegment *const *Segments;    // +0x04
	Vector3 BoundCenter;                 // +0x08, of the bound that is tested, in the world
	Vector3 Center;                      // +0x14
	Matrix34 Matrix;                     // +0x20
	float Radius;                        // +0x50
	const Matrix34 *BoundMatrix;         // +0x54
	phIntersection *const *Intersections;	// +0x58
	int NumHits;                         // +0x5C
	unsigned short *Hits;                // +0x60, the indices of the segments that hit this bound
};

// Whether a segment touches a sphere. Our name, 0x005BC630.
bool TestSphereToSegment(const Vector3 &center, float radius, const phSegment &segment);

#endif
