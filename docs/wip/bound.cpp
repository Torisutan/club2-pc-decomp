// Not exact yet, from src/age/ph/bound.cpp.
#include "ph/bound.h"

// Differs in the order of the terms of the first of the three sums, twice, and in one more register (9 variants).
// 0x005A40C0
bool phBound::TestSegments(phSegmentGroup &group) const
{
	group.NumHits = 0;
	for (int i = 0; i < group.Count; i++) {
		float radius = Radius;
		if (TestSphereToSegment(group.BoundCenter, radius, *group.Segments[i])) {
			phSegment segment;
			segment.Flag = group.Segments[i]->Flag;
			group.BoundMatrix->UnTransform(group.Segments[i]->StartPos, segment.StartPos);
			group.BoundMatrix->UnTransform(group.Segments[i]->EndPos, segment.EndPos);
			if (TestSegment(&segment, group.Intersections[i], group.Intersections[i]->Distance)) {
				group.Hits[group.NumHits] = i;
				group.NumHits++;
			}
		}
	}
	return group.NumHits > 0;
}
