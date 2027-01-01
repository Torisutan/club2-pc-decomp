// Not exact yet, from src/age/ph/bound.cpp.
#include "ph/bound.h"
#include "ph/collisionprim.h"
#include "ph/intersection.h"

// Differs only in the order of the terms of the first of the three sums, twice: retail y, x, z, ours z, y, x (16 lines).
// 9 variants. Round 10: a reference to the segment of the world took away the other 27 lines; for the sums DotTranspose, and Dot and DotProduct
// both ways round (16 or 23 lines), a function as in vector/transformpoint.h with floats or a vector (16), without a local (84).
// Round 11, 12 variants: phSegment::UnTransform (ph/intersection.h) in all forms of the call: 14 to 23 lines. With the flag set after it 14.
// 0x005A40C0
bool phBound::TestSegments(phSegmentGroup &group) const
{
	group.NumHits = 0;
	for (int i = 0; i < group.Count; i++) {
		float radius = Radius;
		if (phCollisionPrim::SegmentSphereTest(group.BoundCenter, radius, *group.Segments[i])) {
			phSegment segment;
			const phSegment &world = *group.Segments[i];
			segment.Flag = world.Flag;
			group.BoundMatrix->UnTransform(world.StartPos, segment.StartPos);
			group.BoundMatrix->UnTransform(world.EndPos, segment.EndPos);
			if (TestSegment(&segment, group.Intersections[i], group.Intersections[i]->Distance)) {
				group.Hits[group.NumHits] = i;
				group.NumHits++;
			}
		}
	}
	return group.NumHits > 0;
}
