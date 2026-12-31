// The file name is from the exe, the names are ours: see octree.h.
#include "ph/octree.h"
#include "core/new.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/bound.h"
#include "ph/polygon.h"
#include <new.h>
#include <string.h>

// 0x0059C880
void phQuadtreeCell::CreateBuffers(int maxPolys, int maxEdges, int maxVerts)
{
#line 285
	Polys = NEW unsigned short[maxPolys];
	PolyBits = NEW unsigned char[(maxPolys + 7) / 8];
	MaxPolys = maxPolys;
	NumPolysFound = 0;
#line 290
	Edges = NEW unsigned short[maxEdges];
	EdgeBits = NEW unsigned char[(maxEdges + 7) / 8];
	MaxEdges = maxEdges;
	NumEdges = 0;
#line 295
	Verts = NEW unsigned short[maxVerts];
	VertBits = NEW unsigned char[(maxVerts + 7) / 8];
	MaxVerts = maxVerts;
	NumVerts = 0;
	Allocated = true;
}

// 0x0059C980
void phQuadtreeCell::FreeBuffers()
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

// 0x0059C9F0
phQuadtreeCell::phQuadtreeCell()
{
	SetNumPolys(0);
	SetFirstPoly(0xffff);
}

// 0x0059CA10
phQuadtreeCell::~phQuadtreeCell()
{
	if (IsParent())
		delete[] Children;
}

// 0x0059CA30
void phQuadtreeCell::GetChildren(phQuadtreeCell **children) const
{
	children[0] = &Children[0];
	children[1] = &Children[1];
	children[2] = &Children[2];
	children[3] = &Children[3];
}

// 0x0059CA60
void phQuadtreeCell::SaveASCII(datBaseTokenizer &tokenizer) const
{
	if (IsParent()) {
		tokenizer.PutDelimiter("s ");
		for (int i = 0; i < 4; i++)
			Children[i].SaveASCII(tokenizer);
	} else {
		tokenizer.PutDelimiter("t ");
		tokenizer.Put(GetNumPolys());
		for (int i = 0; i < GetNumPolys(); i++)
			tokenizer.Put(PolyIndices[GetFirstPoly() + i]);
		tokenizer.Put("\n", 0);
	}
}

// 0x0059CB20
void phQuadtreeCell::Split()
{
#line 805
	Children = NEW phQuadtreeCell[4];
}

// 0x0059CC90
int phQuadtreeCell::CountCells() const
{
	if (IsParent()) {
		int count = 1;
		for (int i = 0; i < 4; i++)
			count += Children[i].CountCells();
		return count;
	}
	return 1;
}

// 0x0059D190
void phQuadtreeCell::CollectEdges(int numEdges) const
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

// 0x0059D260
void phQuadtreeCell::CollectEdgesAndVerts(int numEdges, int numVerts) const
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

// 0x0059D420
void phQuadtreeCell::GetChildren(phQuadtreeCell **children)
{
	const_cast<const phQuadtreeCell *>(this)->GetChildren(children);
}

// 0x0059D430
int phQuadtreeCell::LoadASCII(datBaseTokenizer &tokenizer, int numCells)
{
	if (tokenizer.CheckToken("s")) {
		numCells--;
		Split();
		for (int i = 0; i < 4; i++)
			numCells = Children[i].LoadASCII(tokenizer, numCells);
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

// 0x0059D750
phQuadtreeCell::phQuadtreeCell(datResource &resource)
{
	if (IsParent()) {
		resource.Place(Children);
		phQuadtreeCell *children[4];
		GetChildren(children);
		for (int i = 0; i < 4; i++) {
			if (children[i])
				new (children[i]) phQuadtreeCell(resource);
		}
	}
}
