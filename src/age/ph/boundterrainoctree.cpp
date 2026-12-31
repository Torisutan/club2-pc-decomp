// The file name is ours, after the class in the messages of the exe.
#include "ph/boundterrain.h"
#include "data/resource.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include <new.h>
#include <string.h>

// 0x005C3490
phBoundTerrainOctree8::phBoundTerrainOctree8()
{
	Type = TERRAINOCTREE8;
}

// 0x005C34B0
phBoundTerrainOctree8::phBoundTerrainOctree8(datResource &resource) : phBoundTerrainOctree(resource)
{
}

// 0x005C34D0
bool phBoundTerrainOctree::TestImpactGeometry(phImpact *impact)
{
	return phBoundPolygonal::TestImpactGeometry(impact);
}

// 0x005C34E0
bool phBoundTerrainOctree::TestImpactHotdog(phImpact *impact)
{
	return phBoundPolygonal::TestImpactHotdog(impact);
}

// 0x005C3510
phBoundTerrainOctree::phBoundTerrainOctree()
{
	Unknown8C = 0;
	PolyBits = 0;
	Type = TERRAINOCTREE;
	BitState = 2;
}

// 0x005C3540
phBoundTerrainOctree::~phBoundTerrainOctree()
{
	delete[] PolyBits;
}

// 0x005C3570
bool phBoundTerrainOctree::TestImpactSphere(phImpact *impact)
{
	return phBoundPolygonal::TestImpactSphere(impact);
}

// 0x005C3ED0
void phBoundTerrainOctree::ClearPolyBits() const
{
	if (BitState) {
		memset(PolyBits, 0, (NumPolygons + 7) >> 3);
		BitState = 0;
	}
}

// 0x005C5280
bool phBoundTerrainOctree::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position,
	Vector3 &normal, float &depth, bool isSweep) const
{
	bool isHit = false;
	Vector3 end;
	end.Add(center, axis);
	ClearPolyBits();
	BitState = 1;
	depth = 0.0f;
	if (Root->IsInside(center) || Root->IsInside(end) || Root->IsTouched(center, end, radius)) {
		if (!isSweep) {
			phSegment segment;
			segment.Set(center, end);
			phIntersection intersection;
			if (TestSegment(&segment, &intersection, 1.0f)) {
				position = intersection.Position;
				normal = intersection.Normal;
				depth = intersection.Depth;
				return true;
			}
			position.Zero();
			normal.Zero();
			depth = 0.0f;
			int type = 3;
			isHit = TestCellHotdog(Root, center, end, axis, radius, length, position, normal, depth, &type);
		} else {
			position.Zero();
			normal.Zero();
			depth = 0.0f;
			int type = 3;
			isHit = TestCellSweep(Root, center, end, axis, radius, length, position, normal, depth, &type);
		}
	}
	return isHit;
}

// 0x005C5490
phBoundTerrainOctree::phBoundTerrainOctree(datResource &resource) : phBoundGeometry(resource)
{
	resource.Place(Root);
	resource.Place(PolyBits);
	resource.Place(Unknown98);
	new (Root) phTerrainCell(resource);
}
