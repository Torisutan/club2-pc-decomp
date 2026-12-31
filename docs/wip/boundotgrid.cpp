// Not exact yet, from src/age/ph/boundotgrid.cpp.
#include "ph/boundotgrid.h"

// Differs in the registers of the last sum (9 variants).
// 0x005A42A0
int phBoundOTGrid::GetIndex(const Vector3 &position) const
{
	int z = (int)floor(position.z * InvCellDim) - MinZ;
	int x = (int)floor(position.x * InvCellDim) - MinX;
	if (x >= 0 && x < Width && z >= 0 && z < Depth)
		return z * Width + x;
	return -1;
}

// Retail counts x or z up as a statement of its own, ours folds it into the index (11 variants).
// 0x005A4D00
int phBoundOTGrid::GetNextIndex(int index, const Vector3 &start, const Vector3 &direction) const
{
	int z = index / Width + MinZ;
	int x = index % Width + MinX;
	float timeX;
	if (direction.x > 0.0f)
		timeX = ((x + 1) * CellDim - start.x) / direction.x;
	else if (direction.x < 0.0f)
		timeX = (x * CellDim - start.x) / direction.x;
	else
		timeX = 2.0f;
	float timeZ;
	if (direction.z > 0.0f)
		timeZ = ((z + 1) * CellDim - start.z) / direction.z;
	else if (direction.z < 0.0f)
		timeZ = (z * CellDim - start.z) / direction.z;
	else
		timeZ = 2.0f;
	if (timeX >= 1.0f && timeZ >= 1.0f)
		return -1;
	if (timeX < timeZ) {
		if (direction.x > 0.0f) {
			if (x >= MaxX)
				return -1;
			x++;
		} else {
			if (x <= MinX)
				return -1;
			x--;
		}
	} else {
		if (direction.z > 0.0f) {
			if (z >= MaxZ)
				return -1;
			z++;
		} else {
			if (z <= MinZ)
				return -1;
			z--;
		}
	}
	return GetCellIndex(x, z);
}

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
