// Not exact yet, from src/age/ph/quadtreecell.cpp.
#include "ph/octree.h"

// Not inlined at 0x0059C760.
inline void phQuadtreeCell::GetChildBox(int child, Vector3 &childMin, Vector3 &childMax, const Vector3 &min, const Vector3 &max,
	const Vector3 &center) const
{
	if (child & 1) {
		childMin.x = center.x;
		childMax.x = max.x;
	} else {
		childMin.x = min.x;
		childMax.x = center.x;
	}
	childMax.y = max.y;
	childMin.y = min.y;
	if (child & 2) {
		childMin.z = center.z;
		childMax.z = max.z;
	} else {
		childMin.z = min.z;
		childMax.z = center.z;
	}
}

// Registers: retail holds the cell in eax and copies it there first, everything else is the same (13 variants, with the cell as
// a local, as CurrentCell and as recursion).
// 0x0059CB70
void phQuadtreeCell::FindCell(const Vector3 &point)
{
	phQuadtreeCell *cell = this;
	while (cell->IsParent()) {
		Vector3 center;
		center.x = (BoxMax[CurrentBox].x + BoxMin[CurrentBox].x) * 0.5f;
		float distance = center.x - point.x;
		int child = GetSignBit(distance);
		center.z = (BoxMax[CurrentBox].z + BoxMin[CurrentBox].z) * 0.5f;
		distance = center.z - point.z;
		child += GetSignBit(distance) * 2;
		int nextBox = 1 - CurrentBox;
		GetChildBox(child, BoxMin[nextBox], BoxMax[nextBox], BoxMin[CurrentBox], BoxMax[CurrentBox], center);
		CurrentBox = nextBox;
		cell = &cell->Children[child];
	}
	CurrentCell = cell;
}
