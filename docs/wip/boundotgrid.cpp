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
