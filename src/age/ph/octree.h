// The trees that sort the polygons of a bound, and the memory that all of them share while they are searched. The file names
// octreecell.cpp and quadtreecell.cpp are in the exe, the names are ours.
#ifndef PH_OCTREE_H
#define PH_OCTREE_H

#include "vector/vector3.h"

class datBaseTokenizer;
struct datResource;
class phBoundGeometry;

// One bit for each polygon, edge or vertex that a search has already found.
void ClearBits(unsigned char *bits, int numBits);
inline bool TestAndSetBit(unsigned char *bits, int index)
{
	unsigned char bit = 1 << (index & 7);
	bool wasSet = (bits[index >> 3] & bit) != 0;
	bits[index >> 3] |= bit;
	return wasSet;
}

// 1 if the value is negative. Reads the bits of the float.
inline int GetSignBit(const float &value) { return *(unsigned int *)&value >> 31; }

inline bool IsPointInBox(const Vector3 &point, const Vector3 &min, const Vector3 &max)	// not inlined at 0x0059C7D0
{
	return point.x <= max.x && point.x >= min.x && point.y <= max.y && point.y >= min.y && point.z <= max.z && point.z >= min.z;
}

// A cell of an octree. It is one word: a pointer to its eight children, or, with the highest bit set, the number of its polygons and
// where they start in the table of polygon numbers. Cells inside others are freed with them.
class phOctreeCell {
public:
	phOctreeCell();
	phOctreeCell(datResource &resource);
	~phOctreeCell();

	bool IsParent() const { return !IsLeaf; }
	int GetNumPolys() const { return NumPolys & ~LeafBit; }
	int GetFirstPoly() const { return FirstPoly & ~LeafBit; }
	void SetNumPolys(int numPolys) { NumPolys = numPolys; IsLeaf = 1; }
	void SetFirstPoly(int firstPoly) { FirstPoly = firstPoly; IsLeaf = 1; }

	void GetChildBox(int child, Vector3 &childMin, Vector3 &childMax, const Vector3 &min, const Vector3 &max, const Vector3 &center) const;
	void GetCenter(Vector3 &center, const Vector3 &min, const Vector3 &max) const;
	void GetChildren(phOctreeCell **children) const;
	void GetChildren(phOctreeCell **children);
	void Split();
	void SaveASCII(datBaseTokenizer &tokenizer) const;
	int LoadASCII(datBaseTokenizer &tokenizer, int numCells);
	int CountCells() const;
	void FindCell(const Vector3 &point);    // 0x0059E9C0, 0x0059CB70 in the quadtree
	void CollectEdges(int numEdges) const;
	void CollectEdgesAndVerts(int numEdges, int numVerts) const;

	static void CreateBuffers(int maxPolys, int maxEdges, int maxVerts);
	static void FreeBuffers();
	static bool HasBuffers() { return Allocated; }

private:
	enum { LeafBit = 0x8000 };

	union {
		phOctreeCell *Children;
		struct {
			unsigned short NumPolys;
			unsigned short FirstPoly;
		};
		struct {
			unsigned int : 31;
			unsigned int IsLeaf : 1;
		};
	};

	static phOctreeCell *CurrentCell;
	static bool Allocated;
	static const phBoundGeometry *CurrentBound;
	static int CurrentBox;               // which of the two boxes is that of the current cell
	static unsigned short *Polys;        // what the last search found
	static unsigned char *PolyBits;
	static unsigned short *Edges;
	static unsigned char *EdgeBits;
	static unsigned short *Verts;
	static unsigned char *VertBits;
	static unsigned short *PolyIndices;  // the table of the tree that is in use
	static int MaxPolys;
	static int NumPolysFound;
	static int NumEdges;
	static int MaxEdges;
	static int NumVerts;
	static int MaxVerts;
	static int NextIndex;                // in the table while a tree is loaded
	static Vector3 BoxMin[2];
	static Vector3 BoxMax[2];
};

// A cell of an quadtree. It is one word: a pointer to its four children, or, with the highest bit set, the number of its polygons and
// where they start in the table of polygon numbers. Cells inside others are freed with them.
class phQuadtreeCell {
public:
	phQuadtreeCell();
	phQuadtreeCell(datResource &resource);
	~phQuadtreeCell();

	bool IsParent() const { return !IsLeaf; }
	int GetNumPolys() const { return NumPolys & ~LeafBit; }
	int GetFirstPoly() const { return FirstPoly & ~LeafBit; }
	void SetNumPolys(int numPolys) { NumPolys = numPolys; IsLeaf = 1; }
	void SetFirstPoly(int firstPoly) { FirstPoly = firstPoly; IsLeaf = 1; }

	void GetChildBox(int child, Vector3 &childMin, Vector3 &childMax, const Vector3 &min, const Vector3 &max, const Vector3 &center) const;
	void GetChildren(phQuadtreeCell **children) const;
	void GetChildren(phQuadtreeCell **children);
	void Split();
	void SaveASCII(datBaseTokenizer &tokenizer) const;
	int LoadASCII(datBaseTokenizer &tokenizer, int numCells);
	int CountCells() const;
	void FindCell(const Vector3 &point);    // 0x0059E9C0, 0x0059CB70 in the quadtree
	void CollectEdges(int numEdges) const;
	void CollectEdgesAndVerts(int numEdges, int numVerts) const;

	static void CreateBuffers(int maxPolys, int maxEdges, int maxVerts);
	static void FreeBuffers();
	static bool HasBuffers() { return Allocated; }

private:
	enum { LeafBit = 0x8000 };

	union {
		phQuadtreeCell *Children;
		struct {
			unsigned short NumPolys;
			unsigned short FirstPoly;
		};
		struct {
			unsigned int : 31;
			unsigned int IsLeaf : 1;
		};
	};

	static phQuadtreeCell *CurrentCell;
	static bool Allocated;
	static const phBoundGeometry *CurrentBound;
	static int CurrentBox;               // which of the two boxes is that of the current cell
	static unsigned short *Polys;        // what the last search found
	static unsigned char *PolyBits;
	static unsigned short *Edges;
	static unsigned char *EdgeBits;
	static unsigned short *Verts;
	static unsigned char *VertBits;
	static unsigned short *PolyIndices;  // the table of the tree that is in use
	static int MaxPolys;
	static int NumPolysFound;
	static int NumEdges;
	static int MaxEdges;
	static int NumVerts;
	static int MaxVerts;
	static int NextIndex;                // in the table while a tree is loaded
	static Vector3 BoxMin[2];
	static Vector3 BoxMax[2];
};

#endif
