// A tree that sorts the polygons of a bound. The names phPolytree and Configure and the file name are from the exe, the others are ours.
#ifndef PH_POLYTREE_H
#define PH_POLYTREE_H

#include "core/new.h"
#include "core/output.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/bound.h"
#include "ph/octree.h"
#include "vector/geometry.h"
#include <new.h>

// Cell is phQuadtreeCell or phOctreeCell. Two addresses: the function for quadtrees and the one for octrees.
template <class Cell> class phPolytree {
public:
	phPolytree();
	phPolytree(datResource &resource);
	~phPolytree();

	// Values that are not above 0 stand for the default.
	void Configure(int numPolyIndices, int maxHeight, int maxPerCell, float maxDuplication);
	int CountCells() const { return Root->CountCells(); }
	void LoadASCII(datBaseTokenizer &tokenizer, const phBoundGeometry *bound, int numCells, const Vector3 &min, const Vector3 &max);
	void SaveASCII(datBaseTokenizer &tokenizer) const;

	// All polygons in the cells that the sphere touches.
	void FindPolys(const Vector3 &center, float radius, int &numPolys, unsigned short *&polys) const;
	// Only cells that also touch the oriented box, d is half of its size.
	void FindPolys(const Vector3 &center, float radius, const Matrix34 &box, int &numPolys, unsigned short *&polys) const;
	void FindPolysAndEdges(const Vector3 &center, float radius, const Matrix34 &box, int &numPolys, unsigned short *&polys, int &numEdges,
		unsigned short *&edges) const;
	void FindAll(const Vector3 &center, float radius, const Matrix34 &box, int &numPolys, unsigned short *&polys, int &numEdges,
		unsigned short *&edges, int &numVerts, unsigned short *&verts, bool useBox) const;
	bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;	// 0x005C0150, 0x005C2970
	bool TestSegments(phSegmentGroup &group) const;	// 0x005C0480, 0x005C2CA0

	// The cell where a ray enters the tree, 0 if it misses. Our name. Only TestSegment uses it, which is in docs/wip/polytree.h.
	Cell *FindFirstCell(const Vector3 &start, const Vector3 &direction, Cell *root) const;

	Cell *Root;                          // +0x00
	const phBoundGeometry *Bound;        // +0x04
	int NumPolys;                        // +0x08
	int NumEdges;                        // +0x0C
	int NumVerts;                        // +0x10
	int NumPolyIndices;                  // +0x14
	unsigned short *PolyIndices;         // +0x18
	float MinCellSize;                   // +0x1C
	Vector3 Min;                         // +0x20
	Vector3 Max;                         // +0x2C
	int Unknown38;
	int MaxHeight;                       // +0x3C
	int MaxPerCell;                      // +0x40
	float MaxDuplication;                // +0x44

private:
	// Of TestSegment, nothing reads them. 0x006CE1C8, 0x006CE1D8.
	static int NumHits;
	static int NumPolyTests;
	static int NumCellTests;
	static int NumSegmentTests;
};

template <class Cell> int phPolytree<Cell>::NumHits;
template <class Cell> int phPolytree<Cell>::NumPolyTests;
template <class Cell> int phPolytree<Cell>::NumCellTests;
template <class Cell> int phPolytree<Cell>::NumSegmentTests;

// 0x005BEF20, 0x005C1AF0
template <class Cell> phPolytree<Cell>::phPolytree()
{
	Bound = 0;
	MinCellSize = 0.0f;
	PolyIndices = 0;
#line 332 "..\\phbound/polytree.h"
	Root = NEW Cell;
	MaxHeight = Cell::DefaultMaxHeight;
	MaxPerCell = Cell::DefaultMaxPerCell;
	MaxDuplication = Cell::DefaultMaxDuplication;
}

// 0x005BEF80, 0x005C1B50
template <class Cell> void phPolytree<Cell>::Configure(int numPolyIndices, int maxHeight, int maxPerCell, float maxDuplication)
{
	NumPolyIndices = numPolyIndices;
	if (numPolyIndices < 0) {
		Warningf("phPolytree:Configure - using default max polygons (__TOOL only)");
		NumPolyIndices = 0xffff;
	}
#line 377
	PolyIndices = NEW unsigned short[NumPolyIndices];
	if (maxHeight > 0)
		MaxHeight = maxHeight;
	else
		MaxHeight = Cell::DefaultMaxHeight;
	if (maxPerCell > 0)
		MaxPerCell = maxPerCell;
	else
		MaxPerCell = Cell::DefaultMaxPerCell;
	if (maxDuplication > 0.0f)
		MaxDuplication = maxDuplication;
	else
		MaxDuplication = Cell::DefaultMaxDuplication;
}

// 0x005BF020, 0x005A55F0
template <class Cell> void phPolytree<Cell>::FindPolys(const Vector3 &center, float radius, int &numPolys, unsigned short *&polys) const
{
	Cell::SphereCenter = center;
	Cell::SphereRadius2 = radius * radius;
	Cell::NumPolysFound = 0;
	Cell::PolyIndices = PolyIndices;
	ClearBits(Cell::PolyBits, NumPolys);
	Cell::CurrentBound = Bound;
	Cell::Level = -1;
	Cell::LevelMax[0].Set(Max);
	Cell::LevelMin[0].Set(Min);
	Cell::PolyIndices = PolyIndices;
	Root->CollectPolys(false);
	Cell::CurrentBound = 0;
	Cell::PolyIndices = 0;
	numPolys = Cell::NumPolysFound;
	polys = Cell::Polys;
}

// 0x005BF4F0, 0x005C1FE0
template <class Cell> Cell *phPolytree<Cell>::FindFirstCell(const Vector3 &start, const Vector3 &direction, Cell *root) const
{
	if (NumPolys == 0)
		return 0;
	const Vector3 &min = Cell::BoxMin[Cell::CurrentBox];
	const Vector3 &max = Cell::BoxMax[Cell::CurrentBox];
	Cell::CurrentTime = 0.0f;
	if (IsPointInBox(start, min, max))
		return root->FindCell(start);

	Vector3 center;
	center.Average(min, max);
	Vector3 halfSize;
	halfSize.Subtract(max, center);
	Vector3 localStart;
	localStart.Subtract(start, center);
	float t1, t2;
	if (FUN_0060f800(localStart, direction, halfSize, &t1, &t2) && !(t1 > 1.0f) && !(t2 < 0.0f)) {
		Vector3 point;
		point.AddScaled(start, direction, t1);
		return root->FindCell(point);
	}
	Cell::CurrentCell = 0;
	return 0;
}

// 0x005BF640, 0x005C2130
template <class Cell> void phPolytree<Cell>::FindPolys(const Vector3 &center, float radius, const Matrix34 &box, int &numPolys,
	unsigned short *&polys) const
{
	Cell::SphereCenter = center;
	Cell::SphereRadius2 = radius * radius;
	Cell::Box = box;
	Cell::NumPolysFound = 0;
	Cell::PolyIndices = PolyIndices;
	ClearBits(Cell::PolyBits, NumPolys);
	Cell::CurrentBound = Bound;
	Cell::Level = -1;
	Cell::LevelMax[0].Set(Max);
	Cell::LevelMin[0].Set(Min);
	Cell::PolyIndices = PolyIndices;
	Root->CollectPolys(true);
	Cell::CurrentBound = 0;
	Cell::PolyIndices = 0;
	numPolys = Cell::NumPolysFound;
	polys = Cell::Polys;
}

// 0x005BF100, 0x005C1BF0
template <class Cell> void phPolytree<Cell>::FindPolysAndEdges(const Vector3 &center, float radius, const Matrix34 &box, int &numPolys,
	unsigned short *&polys, int &numEdges, unsigned short *&edges) const
{
	Cell::SphereCenter = center;
	Cell::SphereRadius2 = radius * radius;
	Cell::Box = box;
	Cell::NumPolysFound = 0;
	ClearBits(Cell::PolyBits, NumPolys);
	Cell::CurrentBound = Bound;
	Cell::Level = -1;
	Cell::LevelMax[0].Set(Max);
	Cell::LevelMin[0].Set(Min);
	Cell::PolyIndices = PolyIndices;
	Root->CollectPolys(true);
	Root->CollectEdges(NumEdges);
	Cell::CurrentBound = 0;
	Cell::PolyIndices = 0;
	numPolys = Cell::NumPolysFound;
	polys = Cell::Polys;
	numEdges = Cell::NumEdges;
	edges = Cell::Edges;
}

// 0x005BF270, 0x005C1D60
template <class Cell> void phPolytree<Cell>::FindAll(const Vector3 &center, float radius, const Matrix34 &box, int &numPolys,
	unsigned short *&polys, int &numEdges, unsigned short *&edges, int &numVerts, unsigned short *&verts, bool useBox) const
{
	Cell::SphereCenter = center;
	Cell::SphereRadius2 = radius * radius;
	Cell::Box = box;
	Cell::NumPolysFound = 0;
	ClearBits(Cell::PolyBits, NumPolys);
	Cell::CurrentBound = Bound;
	Cell::Level = -1;
	Cell::LevelMax[0].Set(Max);
	Cell::LevelMin[0].Set(Min);
	Cell::PolyIndices = PolyIndices;
	Root->CollectPolys(useBox);
	Root->CollectEdgesAndVerts(NumEdges, NumVerts);
	Cell::CurrentBound = 0;
	Cell::PolyIndices = 0;
	numPolys = Cell::NumPolysFound;
	polys = Cell::Polys;
	numEdges = Cell::NumEdges;
	edges = Cell::Edges;
	numVerts = Cell::NumVerts;
	verts = Cell::Verts;
}

// 0x005BF400, 0x005C1EF0
template <class Cell> void phPolytree<Cell>::SaveASCII(datBaseTokenizer &tokenizer) const
{
	Cell::PolyIndices = PolyIndices;
	tokenizer.PutDelimiter("otMinCellSize: ");
	tokenizer.Put(MinCellSize);
	tokenizer.PutDelimiter("\n");
	Root->SaveASCII(tokenizer);
	tokenizer.Put("\n", 0);
}

// 0x005BF460, 0x005C1F50
template <class Cell> void phPolytree<Cell>::LoadASCII(datBaseTokenizer &tokenizer, const phBoundGeometry *bound, int numCells,
	const Vector3 &min, const Vector3 &max)
{
	Bound = bound;
	NumPolys = bound->NumPolygons;
	NumEdges = bound->NumEdges;
	NumVerts = bound->NumVertices;
	Min.Set(min);
	Max.Set(max);
	Cell::NextIndex = 0;
	Cell::PolyIndices = PolyIndices;
	Cell::NumPolyIndices = NumPolyIndices;
	tokenizer.MatchToken("otMinCellSize:");
	MinCellSize = tokenizer.GetFloat();
	Root->LoadASCII(tokenizer, numCells);
}

// 0x005C00A0, 0x005C28C0
template <class Cell> phPolytree<Cell>::phPolytree(datResource &resource)
{
	resource.Place(Root);
	new (Root) Cell(resource);
	resource.Place(Bound);
	resource.Place(PolyIndices);
	Cell::CurrentBound = 0;
	Cell::Level = -1;
	Cell::NextIndex = 0;
	Cell::PolyIndices = PolyIndices;
	Cell::NumPolyIndices = NumPolyIndices;
}

// 0x005C0120, 0x005C2940
template <class Cell> phPolytree<Cell>::~phPolytree()
{
	delete Root;
	delete[] PolyIndices;
}

#endif
