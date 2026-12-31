// The file name is in the exe. Names: see bound.h. #line gives an allocation its original line number, which the exe holds.
#include "ph/bound.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/memory.h"
#include "data/resource.h"
#include "data/stream.h"
#include "memory/allocator.h"
#include "ph/materialmgr.h"
#include "ph/polygon.h"
#include <float.h>
#include <malloc.h>
#include <new.h>

char phBoundGeometry::Version = 1;

// 0x005AECD0
void phEdgeNormal::SetNormal(const Vector3 &normal)
{
	Bits = (Bits & 0xffff000000000000) | (((unsigned __int64)FUN_0060d470(normal.z) << 16 | FUN_0060d470(normal.y)) << 16)
		| FUN_0060d470(normal.x);
}

// 0x005AED40
void phEdgeNormal::SetCosine(float cosine)
{
	Bits = (Bits & 0x0000ffffffffffff) | (unsigned __int64)FUN_0060d470(cosine) << 48;
}

// 0x005AED80
void phEdgeNormal::Set(const Vector3 &normal, float cosine)
{
	Bits = ((((unsigned __int64)FUN_0060d470(cosine) << 16 | FUN_0060d470(normal.z)) << 16 | FUN_0060d470(normal.y)) << 16)
		| FUN_0060d470(normal.x);
}

// 0x005AEBF0
void phEdgeNormal::Get(Vector3 &normal, float &cosine) const
{
	normal.x = ((unsigned short)Bits - 32768.0f) * (1.0f / 32768.0f);
	normal.y = ((unsigned short)(Bits >> 16) - 32768.0f) * (1.0f / 32768.0f);
	normal.z = ((unsigned short)(Bits >> 32) - 32768.0f) * (1.0f / 32768.0f);
	cosine = GetCosine();
}

// 0x005AEE00
phBoundGeometry::~phBoundGeometry()
{
	Vector3 *vertices = Vertices;
	phPolygon *polygons = Polygons;
	phPolyPair *edges = Edges;
	delete[] polygons;
	delete[] vertices;
	delete[] edges;
	delete[] Materials;
	delete[] EdgeNormals;
}

// 0x005AEE50
void phBoundGeometry::AllocateEdgeNormals()
{
	memUseHeap heap(3);
#line 138
	EdgeNormals = NEW phEdgeNormal[NumEdges];
}

// 0x005AF670
phMaterial *phBoundGeometry::GetMaterial(int index, int part) const
{
	return Materials[GetMaterialIndex(index, part)];
}

// 0x005AF6A0
int phBoundGeometry::GetMaterialIndex(int index, int part) const
{
	return Polygons[index].Material;
}

// 0x005AF6C0
phMaterial *phBoundGeometry::GetPartMaterial(int part) const
{
	if (Unknown84 != -1)
		return GetMaterialByIndex(Unknown84);
	if (NumMaterials == 1)
		return GetMaterialByIndex(0);
	return phMaterialMgr::Default;
}

// 0x005AF6F0
void phBoundGeometry::SetMaterial(phMaterial *material)
{
	for (int i = 0; i < NumMaterials; i++)
		Materials[i] = material;
	Unknown84 = 0;
}

// 0x005AF720
void phBoundGeometry::SetOffset(const Vector3 &offset)
{
	Vector3 move;
	move.Subtract(offset, Offset);
	if (move.IsNonZero())
		ShiftOffset(move);
}

// 0x005AF790
void phBoundGeometry::ShiftOffset(const Vector3 &offset)
{
	Vector3 *vertices = Vertices;
	for (int i = 0; i < NumVertices; i++)
		vertices[i].Add(offset);
	Vector3 sum;
	sum.Add(Offset, offset);
	phBound::SetOffset(sum);
	CalculateExtents();
}

// The number of the edge between two vertices, -1 if there is none.
// 0x005AF810
int phBoundGeometry::EdgeInList(int vertex1, int vertex2, int numEdges, const phPolyPair *edges)
{
	for (int i = 0; i < numEdges; i++) {
		int a = edges[i].Vertex1;
		int b = edges[i].Vertex2;
		if ((vertex1 == a && vertex2 == b) || (vertex1 == b && vertex2 == a))
			return i;
	}
	return -1;
}

// 0x005AF860
void phBoundGeometry::ComputeEdgeNums()
{
	phPolygon *polygons = Polygons;
	for (int i = 0; i < NumPolygons; i++) {
		int numVertices = Polygons[i].GetNumVertices();
		int last = Polygons[i].GetVertexIndex(numVertices - 1);
		unsigned short side = numVertices - 1;
		for (int j = 0; j < numVertices; j++) {
			int vertex = Polygons[i].GetVertexIndex(j);
			int edge = EdgeInList(last, vertex, NumEdges, Edges);
			if (edge < 0) {
				Warningf("BoundGeom : ComputeEdgeNums: ERROR: edge missing!\n");
				edge = 0;
			}
			polygons[i].SetEdge(side, edge);
			side = j;
			last = vertex;
		}
	}
}

// Each edge gets the average of the normals of its polygons.
// 0x005AF970
void phBoundGeometry::CalculateEdgeNormals()
{
	char *numPolygons;
	unsigned short *firstPolygons;
	bool isAllocated;
	if (NumEdges <= 256) {
		numPolygons = (char *)_alloca(NumEdges);
		firstPolygons = (unsigned short *)_alloca(NumEdges * sizeof(unsigned short));
		isAllocated = false;
	} else {
		Warningf("phBoundGeometry:CalculateEdgeNormals() - temporary dynamic memory allocation");
#line 2862
		numPolygons = (char *)AllocateAligned(NumEdges, 4, __FILE__, __LINE__);
		firstPolygons = (unsigned short *)AllocateAligned(NumEdges * sizeof(unsigned short), 4, __FILE__, __LINE__);
		isAllocated = true;
	}
	if (NumEdges <= 0)
		return;
	int i;
	for (i = 0; i < NumEdges; i++)
		numPolygons[i] = 0;
	for (i = 0; i < NumPolygons; i++) {
		const phPolygon &polygon = Polygons[i];
		Vector3 normal;
		normal.Set(polygon.Normal);
		int numVertices = polygon.GetNumVertices();
		for (int j = 0; j < numVertices; j++) {
			int edge = polygon.Edges[j];
			if (numPolygons[edge] == 0) {
				EdgeNormals[edge].SetNormal(normal);
				EdgeNormals[edge].SetCosine(1.0f);
				numPolygons[edge] = 1;
				firstPolygons[edge] = i;
			} else if (numPolygons[edge] == 1) {
				numPolygons[edge] = 2;
				firstPolygons[edge] = 0xffff;
				Vector3 sum;
				EdgeNormals[edge].GetNormal(sum);
				sum.Add(normal);
				EdgeNormals[edge].SetNormal(sum);
				float mag2 = sum.Mag2();
				if (mag2 > 0.0f) {
					sum.Scale(1.0f / sqrtf(mag2));
					EdgeNormals[edge].SetNormal(sum);
					EdgeNormals[edge].SetCosine(sum.Dot(normal));
				} else {
					Warningf("Edge %i (poly:%i) (verts:%i,%i) has a zero normal vector", edge, i, Edges[edge].Vertex1, Edges[edge].Vertex2);
					EdgeNormals[edge].SetCosine(0.0f);
				}
			} else {
				Warningf("Edge %i (poly:%i) (verts:%i,%i) has >2 connecting polygons", edge, i, Edges[edge].Vertex1, Edges[edge].Vertex2);
			}
		}
	}
	for (i = 0; i < NumEdges; i++) {
		if (Edges[i].Vertex1 == Edges[i].Vertex2) {
			if (phConfig::IsDebugOn(6))
				Errorf("phBoundGeometry::CalculateEdgeNormals() - degenerate edge");
			else
				Warningf("phBoundGeometry::CalculateEdgeNormals() - degenerate edge");
			EdgeNormals[i].SetCosine(0.0f);
		}
	}
	if (isAllocated) {
		FreeAligned(numPolygons);
		FreeAligned(firstPolygons);
	}
}

// 0x005AFCD0
bool phBoundGeometry::TestImpactBox(phImpact *impact)
{
	return phBoundPolygonal::TestImpactBox(impact);
}

// 0x005AFCE0
void phBoundGeometry::CalculateExtents()
{
	if (NumVertices == 0) {
		Min.Zero();
		Max.Zero();
		UpdateTolerance();
		CalculateSpheres();
		return;
	}
	Max.x = Max.y = Max.z = -FLT_MAX;
	Min.x = Min.y = Min.z = FLT_MAX;
	for (int i = 0; i < NumVertices; i++) {
		if (Max.x < Vertices[i].x)
			Max.x = Vertices[i].x;
		if (Min.x > Vertices[i].x)
			Min.x = Vertices[i].x;
		if (Max.y < Vertices[i].y)
			Max.y = Vertices[i].y;
		if (Min.y > Vertices[i].y)
			Min.y = Vertices[i].y;
		if (Max.z < Vertices[i].z)
			Max.z = Vertices[i].z;
		if (Min.z > Vertices[i].z)
			Min.z = Vertices[i].z;
	}
	UpdateTolerance();
	CalculateSpheres();
}

// 0x005AFDE0
phBoundGeometry::phBoundGeometry()
{
	NumVertices = 0;
	NumMaterials = 0;
	NumEdges = 0;
	NumPolygons = 0;
	Vertices = 0;
	Polygons = 0;
	Edges = 0;
	Materials = 0;
	EdgeNormals = 0;
	Type = GEOMETRY;
	Unknown84 = -1;
}

// 0x005AFE50
void phBoundGeometry::Init(int numVertices, int numMaterials, int numEdges, int numPolygons)
{
	memUseHeap heap(3);
	NumVertices = numVertices;
	NumEdges = numEdges;
	NumPolygons = numPolygons;
	NumMaterials = numMaterials;
#line 124
	Vertices = NEW Vector3[AlignVertices(numVertices)];
	Edges = NEW phPolyPair[NumEdges];
	Polygons = NEW phPolygon[NumPolygons];
	Materials = NEW phMaterial *[NumMaterials];
	EdgeNormals = 0;
}

// Returns 1, or a negative number for an error.
// 0x005B0E60
int phBoundGeometry::LoadBinary(Stream *stream, const Vector3 *scale)
{
	memUseHeap heap(3);
	stream->ReadByte(&Version, 1);
	stream->ReadInt(&NumVertices, 1);
	int numMaterials;
	stream->ReadInt(&numMaterials, 1);
	NumMaterials = numMaterials;
	stream->ReadInt(&NumPolygons, 1);
	Init(NumVertices, NumMaterials, NumEdges, NumPolygons);
	Vector3 *vertices = Vertices;
	stream->ReadFloat(vertices, NumVertices * 3);
	int i;
	for (i = NumVertices; i < AlignVertices(NumVertices); i++)
		vertices[i].Zero();
	if (scale) {
		for (i = 0; i < NumVertices; i++)
			vertices[i].Multiply(*scale);
	}
	for (i = 0; i < NumMaterials; i++)
		Materials[i] = phMaterialMgr::GetInstance()->Load(stream);
	phPolygon *polygons = Polygons;
	for (i = 0; i < NumPolygons; i++) {
		unsigned short v[4];
		stream->ReadShort(v, 4);
		polygons[i].SetVertex(0, v[0]);
		polygons[i].SetVertex(1, v[1]);
		polygons[i].SetVertex(2, v[2]);
		polygons[i].SetVertex(3, v[3]);
		polygons[i].CalculateNormal(Vertices);
		unsigned short material;
		stream->ReadShort(&material, 1);
		if (material > 255) {
			Errorf("phBoundGeometry::LoadBinary - material>255 for poly %d", i);
			return -1;
		}
		if (material >= NumMaterials) {
			// The first number is a vertex, not the material.
			Errorf("phBoundGeometry::LoadBinary - material>=NumMaterials (%d,%d) on poly %d", v[0], NumMaterials, i);
			return -2;
		}
		polygons[i].Material = material;
		if (polygons[i].Normal.Mag2() < 0.9f) {
			Warningf("phBoundGeometry::LoadBinary - Polygon %i has a non-unit normal vector", i);
			if (Polygons[i].IsQuad()) {
				Warningf(" verts (%d,%d,%d,%d)", v[0], v[1], v[2], v[3]);
				Warningf(" 0(%.1f,%.1f,%.1f) 1(%.1f,%.1f,%.1f) 2(%.1f,%.1f,%.1f) 3(%.1f,%.1f,%.1f)", Vertices[v[0]].x, Vertices[v[0]].y,
					Vertices[v[0]].z, Vertices[v[1]].x, Vertices[v[1]].y, Vertices[v[1]].z, Vertices[v[2]].x, Vertices[v[2]].y,
					Vertices[v[2]].z, Vertices[v[3]].x, Vertices[v[3]].y, Vertices[v[3]].z);
			} else {
				Warningf(" verts (%d,%d,%d)", v[0], v[1], v[2]);
				Warningf(" 0(%.1f,%.1f,%.1f) 1(%.1f,%.1f,%.1f) 2(%.1f,%.1f,%.1f)", Vertices[v[0]].x, Vertices[v[0]].y, Vertices[v[0]].z,
					Vertices[v[1]].x, Vertices[v[1]].y, Vertices[v[1]].z, Vertices[v[2]].x, Vertices[v[2]].y, Vertices[v[2]].z);
			}
			i--;
			NumPolygons--;
		}
	}
	stream->Close();
	PostLoadCompute();
	if (IsOffset)
		SetCentroid(Offset);
	return 1;
}

// 0x005B1290
void phBoundGeometry::ComputeEdges()
{
	phPolyPair *oldEdges = Edges;
	int numNew = 0;
	int maxNew = NumPolygons * 3;
	for (int i = NumPolygons - 1; i >= 0; i--)
		maxNew += Polygons[i].GetNumVertices() >> 2;
#line 2694
	phPolyPair *newEdges = NEW phPolyPair[maxNew];
	for (i = 0; i < NumPolygons; i++) {
		int numVertices = Polygons[i].GetNumVertices();
		int last = Polygons[i].GetVertexIndex(numVertices - 1);
		for (int j = 0; j < numVertices; j++) {
			int vertex = Polygons[i].GetVertexIndex(j);
			if (EdgeInList(last, vertex, numNew, newEdges) < 0 && EdgeInList(last, vertex, NumEdges, Edges) < 0) {
				newEdges[numNew++].Set(last, vertex);
			}
			last = vertex;
		}
	}
	if (numNew > 0) {
#line 2714
		phPolyPair *edges = NEW phPolyPair[NumEdges + numNew];
		for (i = 0; i < NumEdges; i++)
			edges[i] = Edges[i];
		for (int j = 0; j < numNew; i++, j++)
			edges[i] = newEdges[j];
		delete[] oldEdges;
		Edges = edges;
	}
	delete[] newEdges;
	NumEdges += numNew;
}

// 0x005B14D0
void phBoundGeometry::ComputeEdgeNormals()
{
	if (NumEdges == 0)
		return;
	if (EdgeNormals) {
		Warningf("phBoundGeom:ComputeEdgeNormals called twice!\n");
		return;
	}
	AllocateEdgeNormals();
	CalculateEdgeNormals();
}

// 0x005B2D60
bool phBoundGeometry::LoadOldBinary(const char *name, const Vector3 *scale)
{
	Stream *stream = ASSETP->Open("bound", name, "bbnd", false, true);
	if (stream) {
		int error = LoadBinary(stream, scale);
		if (error > 0)
			return true;
		Errorf("phBoundGeometry:LoadBinary - error %d loading binary file", error);
		Errorf("                              while loading file '%s'", name);
		stream->Close();
	}
	return false;
}

// 0x005B3B90
void phBoundGeometry::Copy(const phBound *bound)
{
	const phBoundGeometry *other = (const phBoundGeometry *)bound;
	Vector3 *vertices = Vertices;
	phPolyPair *edges = Edges;
	phPolygon *polygons = Polygons;
	phMaterial **materials = Materials;
	phEdgeNormal *edgeNormals = EdgeNormals;
	*this = *other;
	if (phConfig::IsRefCountingEnabled())
		RefCount = 0;
	Vertices = vertices;
	Polygons = polygons;
	Edges = edges;
	Materials = materials;
	EdgeNormals = edgeNormals;
	int i;
	for (i = 0; i < NumVertices; i++)
		Vertices[i].Set(other->Vertices[i]);
	for (i = 0; i < NumEdges; i++) {
		Edges[i].Set(other->Edges[i]);
		EdgeNormals[i] = other->EdgeNormals[i];
	}
	for (i = 0; i < NumPolygons; i++)
		Polygons[i].Copy(other->Polygons[i]);
	for (i = 0; i < NumMaterials; i++)
		Materials[i] = other->Materials[i];
}
