// The file name is ours.
#include "ph/boundterrain.h"
#include "data/resource.h"
#include "ph/octree.h"
#include "vector/geometry.h"
#include <new.h>

// 0x005CD240
bool phTerrainCell::IsInside(const Vector3 &point) const
{
	if (point.x < Min.x || point.x > Max.x || point.y < Min.y || point.y > Max.y || point.z < Min.z || point.z > Max.z)
		return false;
	return true;
}

// 0x005CD7A0
bool phTerrainCell::IsTouched(const Vector3 &start, const Vector3 &end, float radius) const
{
	return FUN_00611360(start, end, radius, Min, Max);
}

// 0x005CD7C0
phTerrainCell *phTerrainCell::FindCell(const Vector3 &point)
{
	phTerrainCell *cell = this;
	while (cell->Children) {
		float x = (cell->Max.x + cell->Min.x) * 0.5f - point.x;
		float y = (cell->Max.y + cell->Min.y) * 0.5f - point.y;
		float z = (cell->Max.z + cell->Min.z) * 0.5f - point.z;
		cell = &cell->Children[GetSignBit(x) + GetSignBit(y) * 2 + GetSignBit(z) * 4];
	}
	return cell;
}

// 0x005CDA40
phTerrainCell::phTerrainCell(datResource &resource)
{
	resource.Place(Children);
	if (Children) {
		for (int i = 0; i < 8; i++)
			new (&Children[i]) phTerrainCell(resource);
	}
	resource.Place(Polys);
}
