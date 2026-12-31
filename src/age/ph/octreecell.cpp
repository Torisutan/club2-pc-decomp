// The file name is from the exe, the names are ours: see octree.h.
#include "ph/octree.h"
#include "core/new.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/bound.h"
#include "ph/polygon.h"
#include <new.h>
#include <string.h>

// 0x0059E670
void phOctreeCell::CreateBuffers(int maxPolys, int maxEdges, int maxVerts)
{
#line 366
	Polys = NEW unsigned short[maxPolys];
	PolyBits = NEW unsigned char[(maxPolys + 7) / 8];
	MaxPolys = maxPolys;
	NumPolysFound = 0;
#line 371
	Edges = NEW unsigned short[maxEdges];
	EdgeBits = NEW unsigned char[(maxEdges + 7) / 8];
	MaxEdges = maxEdges;
	NumEdges = 0;
#line 376
	Verts = NEW unsigned short[maxVerts];
	VertBits = NEW unsigned char[(maxVerts + 7) / 8];
	MaxVerts = maxVerts;
	NumVerts = 0;
	Allocated = true;
}

// 0x0059E770
void phOctreeCell::FreeBuffers()
{
	delete[] VertBits;
	delete[] Verts;
	delete[] EdgeBits;
	delete[] Edges;
	delete[] PolyBits;
	delete[] Polys;
	VertBits = 0;
	Verts = 0;
	EdgeBits = 0;
	Edges = 0;
	PolyBits = 0;
	Polys = 0;
	Allocated = false;
}

// 0x0059E7E0
phOctreeCell::phOctreeCell()
{
	SetNumPolys(0);
	SetFirstPoly(0x7fff);
}

// 0x0059E800
void phOctreeCell::GetChildren(phOctreeCell **children) const
{
	children[0] = &Children[0];
	children[1] = &Children[1];
	children[2] = &Children[2];
	children[3] = &Children[3];
	children[4] = &Children[4];
	children[5] = &Children[5];
	children[6] = &Children[6];
	children[7] = &Children[7];
}

// 0x0059E850
void phOctreeCell::SaveASCII(datBaseTokenizer &tokenizer) const
{
	if (IsParent()) {
		tokenizer.PutDelimiter("s ");
		phOctreeCell *children[8];
		GetChildren(children);
		for (int i = 0; i < 8; i++) {
			if (children[i]) {
				children[i]->SaveASCII(tokenizer);
			} else {
				tokenizer.PutDelimiter("t ");
				tokenizer.Put(0);
			}
		}
	} else {
		tokenizer.PutDelimiter("t ");
		tokenizer.Put(GetNumPolys());
		for (int i = 0; i < GetNumPolys(); i++)
			tokenizer.Put(PolyIndices[GetFirstPoly() + i]);
	}
	tokenizer.Put("\n", 0);
}

// 0x0059E930
void phOctreeCell::Split()
{
#line 1923
	Children = NEW phOctreeCell[8];
}

// 0x0059EAD0
int phOctreeCell::CountCells() const
{
	if (IsParent()) {
		phOctreeCell *children[8];
		GetChildren(children);
		int i = 0;
		int count = 1;
		for (; i < 8; i++) {
			if (children[i])
				count += children[i]->CountCells();
			else
				count++;
		}
		return count;
	}
	return 1;
}

// 0x0059F2A0
void ClearBits(unsigned char *bits, int numBits)
{
	memset(bits, 0, (numBits + 7) >> 3);
}

// 0x0059F2D0
void phOctreeCell::CollectEdges(int numEdges) const
{
	ClearBits(EdgeBits, numEdges);
	NumEdges = 0;
	const phPolygon *polygons = CurrentBound->Polygons;
	for (int i = 0; i < NumPolysFound; i++) {
		const phPolygon &polygon = polygons[Polys[i]];
		for (int j = polygon.GetNumVertices(); --j >= 0; ) {
			unsigned short edge = polygon.Neighbors[j];
			if (!TestAndSetBit(EdgeBits, edge))
				Edges[NumEdges++] = edge;
		}
	}
}

// 0x0059F3A0
void phOctreeCell::CollectEdgesAndVerts(int numEdges, int numVerts) const
{
	ClearBits(EdgeBits, numEdges);
	ClearBits(VertBits, numVerts);
	NumEdges = 0;
	NumVerts = 0;
	const phPolygon *polygons = CurrentBound->Polygons;
	for (int i = 0; i < NumPolysFound; i++) {
		const phPolygon &polygon = polygons[Polys[i]];
		for (int j = polygon.GetNumVertices(); --j >= 0; ) {
			unsigned short edge = polygon.Neighbors[j];
			if (!TestAndSetBit(EdgeBits, edge))
				Edges[NumEdges++] = edge;
			unsigned short vertex = polygon.Vertices[j];
			if (!TestAndSetBit(VertBits, vertex))
				Verts[NumVerts++] = vertex;
		}
	}
}

// 0x0059F4F0
void phOctreeCell::GetChildren(phOctreeCell **children)
{
	const_cast<const phOctreeCell *>(this)->GetChildren(children);
}

// 0x0059F880
phOctreeCell::phOctreeCell(datResource &resource)
{
	if (IsParent()) {
		resource.Place(Children);
		phOctreeCell *children[8];
		GetChildren(children);
		for (int i = 0; i < 8; i++) {
			if (children[i])
				new (children[i]) phOctreeCell(resource);
		}
	}
}

// 0x0059F8E0
phOctreeCell::~phOctreeCell()
{
	if (IsParent())
		delete[] Children;
}

// 0x0059F920
int phOctreeCell::LoadASCII(datBaseTokenizer &tokenizer, int numCells)
{
	if (tokenizer.CheckToken("s")) {
		numCells--;
		Split();
		phOctreeCell *children[8];
		GetChildren(children);
		for (int i = 0; i < 8; i++) {
			if (children[i]) {
				numCells = children[i]->LoadASCII(tokenizer, numCells);
			} else {
				phOctreeCell cell;
				numCells = cell.LoadASCII(tokenizer, numCells);
			}
		}
		return numCells;
	}
	tokenizer.CheckToken("t");
	numCells--;
	SetNumPolys(tokenizer.GetInt());
	SetFirstPoly(NextIndex);
	NextIndex += GetNumPolys();
	for (int i = 0; i < GetNumPolys(); i++)
		PolyIndices[GetFirstPoly() + i] = tokenizer.GetInt();
	return numCells;
}
