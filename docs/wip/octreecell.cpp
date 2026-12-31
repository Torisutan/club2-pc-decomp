// Not exact yet, from src/age/ph/octreecell.cpp.
#include "ph/octree.h"

// Not inlined at 0x0059E5F0.
inline void phOctreeCell::GetChildBox(int child, Vector3 &childMin, Vector3 &childMax, const Vector3 &min, const Vector3 &max,
	const Vector3 &center) const
{
	if (child & 1) {
		childMin.x = center.x;
		childMax.x = max.x;
	} else {
		childMin.x = min.x;
		childMax.x = center.x;
	}
	if (child & 4) {
		childMin.y = center.y;
		childMax.y = max.y;
	} else {
		childMin.y = min.y;
		childMax.y = center.y;
	}
	if (child & 2) {
		childMin.z = center.z;
		childMax.z = max.z;
	} else {
		childMin.z = min.z;
		childMax.z = center.z;
	}
}

// Not inlined at 0x0059E980.
inline void phOctreeCell::GetCenter(Vector3 &center, const Vector3 &min, const Vector3 &max) const
{
	center.Set((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f, (min.z + max.z) * 0.5f);
}

// Registers, and retail works out the address of the child before the call of GetChildBox (tried with the forms of the
// quadtree, 4 variants).
// 0x0059E9C0
void phOctreeCell::FindCell(const Vector3 &point)
{
	phOctreeCell *cell = this;
	while (cell->IsParent()) {
		Vector3 center;
		const Vector3 &min = BoxMin[CurrentBox];
		const Vector3 &max = BoxMax[CurrentBox];
		center.x = (max.x + min.x) * 0.5f;
		float distance = center.x - point.x;
		int child = GetSignBit(distance);
		center.y = (max.y + min.y) * 0.5f;
		distance = center.y - point.y;
		child += GetSignBit(distance) * 4;
		center.z = (max.z + min.z) * 0.5f;
		distance = center.z - point.z;
		child += GetSignBit(distance) * 2;
		int nextBox = 1 - CurrentBox;
		GetChildBox(child, BoxMin[nextBox], BoxMax[nextBox], min, max, center);
		CurrentBox = nextBox;
		cell = &cell->Children[child];
	}
	CurrentCell = cell;
}
