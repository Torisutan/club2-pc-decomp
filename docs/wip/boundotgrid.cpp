// Not exact yet, from src/age/ph/boundotgrid.cpp.
#include "ph/boundotgrid.h"
#include "ph/intersection.h"
#include "vector/mathutil.h"
#include <float.h>
#include <malloc.h>
#include <string.h>

// 7 variants. Differs only in the order of the two terms of maxZ (retail loads the radius first), in whatever order they are written.
// 0x005A4FB0
bool phBoundOTGrid::TestSegments(phSegmentGroup &group) const
{
	int size = (group.Count + 7) >> 3;
	unsigned char *hits = (unsigned char *)alloca(size);
	memset(hits, 0, size);
	int minX = ::Max(MinX, (int)floor((group.Center.x - group.Radius) * InvCellDim));
	int maxX = ::Min(MaxX, (int)floor((group.Center.x + group.Radius) * InvCellDim));
	int minZ = ::Max(MinZ, (int)floor((group.Center.z - group.Radius) * InvCellDim));
	int maxZ = ::Min(MaxZ, (int)floor((group.Center.z + group.Radius) * InvCellDim));
	Vector3 boundCenter;
	boundCenter = group.BoundCenter;
	bool isHit = false;
	for (int x = minX; x <= maxX; x++) {
		for (int z = minZ; z <= maxZ; z++) {
			int index = GetCellIndex(x, z);
			phBoundOctree &octree = Octrees[index];
			octree.GetWorldOffset(*group.BoundMatrix, group.BoundCenter);
			if (octree.TestSegments(group)) {
				isHit = true;
				for (int i = 0; i < group.NumHits; i++) {
					int hit = group.Hits[i];
					hits[hit >> 3] |= 1 << (hit & 7);
					group.Intersections[hit]->Part = index;
				}
			}
		}
	}
	// Each octree has written its own hits.
	if (isHit && (minX != maxX || minZ != maxZ)) {
		group.NumHits = 0;
		for (int i = 0; i < group.Count; i++) {
			unsigned char bit = 1 << (i & 7);
			if (hits[i >> 3] & bit)
				group.Hits[group.NumHits++] = i;
		}
	}
	group.BoundCenter = boundCenter;
	return isHit;
}
