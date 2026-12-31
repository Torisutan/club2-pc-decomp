// phBoundTerrainOctree is in messages of the exe, phBoundTerrain and phBoundTerrainLocal are in Midtown Madness 2, where they were
// other classes. Some overrides of phBoundTerrain and phBoundTerrain6 are still missing here.
#ifndef PH_BOUNDTERRAIN_H
#define PH_BOUNDTERRAIN_H

#include "ph/bound.h"

class phEdgeIntersection;

// A cell of the octree of a terrain, with its own box. All names are ours.
struct phTerrainCellPolys {
	Vector3 Min;                         // +0x00
	Vector3 Max;                         // +0x0C
	unsigned short NumPolys;             // +0x18
	unsigned short Polys[1];             // +0x1A
};

class phTerrainCell {
public:
	phTerrainCell(datResource &resource);

	bool IsInside(const Vector3 &point) const;
	bool IsTouched(const Vector3 &center, float radius) const;
	bool IsTouched(const Vector3 &start, const Vector3 &end, float radius) const;
	phTerrainCell *FindCell(const Vector3 &point);

	Vector3 Min;                         // +0x00
	Vector3 Max;                         // +0x0C
	phTerrainCell *Children;             // +0x18, eight of them
	phTerrainCellPolys *Polys;           // +0x1C
};

// A grid of columns along x and rows along z. Our name, as are those of its members.
class phBoundTerrain : public phBoundGeometry {
public:
	phBoundTerrain();                                    // 0x005C6750
	virtual ~phBoundTerrain();                           // 0x005C67D0

	virtual bool TestImpactGeometry(phImpact *impact);

	// 0x005C9120, the edges of this bound against the polygons of the other
	void TestEdges(const phBoundPolygonal *other, const Matrix34 &otherMatrix, phEdgeIntersection *intersections, int *count) const;
	// 0x005C94E0, the edges of a bound that has not many vertices against the polygons of this one
	void TestSmallBound(const phBoundPolygonal *other, const Matrix34 &matrix, const Matrix34 &lastMatrix, float margin,
		phEdgeIntersection *intersections, int *count, Vector3 &position, bool useLast) const;
	bool TestBoundTerrainPoly(phImpact *impact, phEdgeIntersection *intersectionsA, int *countA, phEdgeIntersection *intersectionsB,
		int *countB);
	int FindCell(float x, float z, int *column, int *row) const;
	void ClearPolyBits() const;

protected:
	bool Unknown8C;
	int Unknown90[3];
	int NumColumns;                      // +0x9C
	int UnknownA0;
	int NumRows;                         // +0xA4
	int UnknownA8[2];
	unsigned short *UnknownB0;
	unsigned short *UnknownB4;           // one for each cell
	unsigned short *UnknownB8;
	unsigned char *PolyBits;             // +0xBC
	int *UnknownC0;
	Vector3 InvCellSize;                 // +0xC4
	unsigned short *Cells;               // +0xD0, what the last search found
	int NumCells;                        // +0xD4
	mutable int BitState;                // +0xD8, 0 if PolyBits is clear
};

// Our name.
class phBoundTerrain6 : public phBoundTerrain {
public:
	phBoundTerrain6();                                   // 0x005C5500

	virtual bool TestImpactGeometry(phImpact *impact);

	int TestEdges(const phBoundPolygonal *other, const Matrix34 &matrix, const Matrix34 &otherMatrix, phEdgeIntersection *intersections,
		int *count) const;
	bool TestBoundTerrainPoly(phImpact *impact, phEdgeIntersection *intersectionsA, int *countA, phEdgeIntersection *intersectionsB,
		int *countB);
};

class phBoundTerrainOctree : public phBoundGeometry {
public:
	phBoundTerrainOctree();                              // 0x005C3510
	phBoundTerrainOctree(datResource &resource);         // 0x005C5490
	virtual ~phBoundTerrainOctree();                     // 0x005C3540

	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;
	virtual bool TestImpactSphere(phImpact *impact);
	virtual bool TestImpactHotdog(phImpact *impact);
	virtual bool TestImpactGeometry(phImpact *impact);

protected:
	void ClearPolyBits() const;	// our name
	// These go down the tree. Our names.
	bool TestCellHotdog(const phTerrainCell *cell, const Vector3 &start, const Vector3 &end, const Vector3 &axis, float radius,
		float length, Vector3 &position, Vector3 &normal, float &depth, int *type) const;	// 0x005C3580
	bool TestCellSphere(const phTerrainCell *cell, const Vector3 &center, float radius, Vector3 &position, Vector3 &normal,
		float &depth) const;	// 0x005C4290
	bool TestCellSweep(const phTerrainCell *cell, const Vector3 &start, const Vector3 &end, const Vector3 &axis, float radius,
		float length, Vector3 &position, Vector3 &normal, float &depth, int *type) const;	// 0x005C4950

	int Unknown8C;
	phTerrainCell *Root;                 // +0x90
	unsigned char *PolyBits;             // +0x94
	void *Unknown98;                     // not freed
	int Unknown9C;
	mutable int BitState;                // +0xA0, 0 if PolyBits is clear
};

// Our name.
class phBoundTerrainOctree8 : public phBoundTerrainOctree {
public:
	phBoundTerrainOctree8();                             // 0x005C3490
	phBoundTerrainOctree8(datResource &resource);        // 0x005C34B0
};

#endif
