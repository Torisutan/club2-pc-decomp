// The file name is in the exe, the names are ours.
#include "mceffects/mcshadow.h"

#include "core/new.h"
#include "cranimation/skeldata.h"
#include "cranimation/skeleton.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "gfx/color.h"
#include "gfx/edgemodel.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "mceffects/mceffects.h"
#include "vector/vector4.h"
#include <malloc.h>
#include <string.h>

extern const char *ModelFolder;                          // 0x00675518, our name

static gfxEdgeModel *Models[2];                          // 0x006B1238, for each kind
static gfxEdgeModel *RiderModel;                         // 0x006B1240
static Matrix34 Unknown006B1244;                         // 0x006B1244, not used

// 0x0050B960
mcCarShadow::mcCarShadow()
{
	Kind = KIND_CAR;
	Rider = 0;
}

// 0x0050B970
mcCarShadow::~mcCarShadow()
{
	Rider = 0;
}

// 0x0050B980
void LoadCarShadows()
{
	Models[mcCarShadow::KIND_CAR] = gfxEdgeModel::Create("model/carshadow_x");
	Models[mcCarShadow::KIND_BIKE] = gfxEdgeModel::Create("model/bikeshadow_x");
	RiderModel = gfxEdgeModel::Create("model/ridershadow_x");
}

// 0x0050B9C0
mcShadowModel::mcShadowModel()
{
	Triangles = 0;
	Vertices = 0;
	Edges = 0;
	NumVertices = 0;
	NumTriangles = 0;
	NumEdges = 0;
	NumOutlineEdges = 0;
	NumFrontTriangles = 0;
	Neighbors = 0;
}

// 0x0050B9E0
void mcShadowModel::Free()
{
	if (Triangles) {
		delete[] Triangles;
		Triangles = 0;
	}
	if (Vertices) {
		delete[] Vertices;
		Vertices = 0;
	}
	if (Neighbors) {
		delete[] Neighbors;
		Neighbors = 0;
	}
	if (Edges) {
		delete[] Edges;
		Edges = 0;
	}
	NumVertices = 0;
	NumTriangles = 0;
	NumEdges = 0;
	NumOutlineEdges = 0;
	NumFrontTriangles = 0;
}

// 0x0050BA50
void mcShadowModel::DrawOutline()
{
	for (int i = 0; i < NumEdges; i++) {
		if (Edges[i].IsOutline) {
			vglBegin(gfxLines, 2);
			vgl_VERTEX_VCT1(Vertices[Edges[i].Vertices[0]]);
			vgl_VERTEX_VCT1(Vertices[Edges[i].Vertices[1]]);
			vglEnd();
		}
	}
}

// 0x0050BD60
void mcShadowModel::FindEdges()
{
#line 427 "mcshadow.cpp"
	Edge *edges = NEW Edge[NumTriangles * 4];
	int count = 0;
	int i;
	for (i = 0; i < NumTriangles; i++) {
		edges[count].Triangles[0] = i;
		edges[count].Vertices[0] = Triangles[i].Vertices[0];
		edges[count].Vertices[1] = Triangles[i].Vertices[1];
		edges[count].Sides[0] = 0;
		count++;
		edges[count].Triangles[0] = i;
		edges[count].Vertices[0] = Triangles[i].Vertices[1];
		edges[count].Vertices[1] = Triangles[i].Vertices[2];
		edges[count].Sides[0] = 1;
		count++;
		edges[count].Triangles[0] = i;
		edges[count].Vertices[0] = Triangles[i].Vertices[2];
		edges[count].Vertices[1] = Triangles[i].Vertices[0];
		edges[count].Sides[0] = 2;
		count++;
	}
	NumEdges = count;
	count = 0;
#line 473
	bool *used = NEW bool[NumEdges];
	for (i = 0; i < NumEdges; i++)
		used[i] = false;
	for (i = 0; i < NumEdges; i++) {
		for (int j = 0; j < NumEdges; j++) {
			if (!used[i] && !used[j] && i != j &&
				(edges[i].Vertices[0] == edges[j].Vertices[0] || edges[i].Vertices[0] == edges[j].Vertices[1]) &&
				(edges[i].Vertices[1] == edges[j].Vertices[0] || edges[i].Vertices[1] == edges[j].Vertices[1])) {
				used[i] = true;
				used[j] = true;
				Edges[count].Triangles[0] = edges[i].Triangles[0];
				Edges[count].Sides[0] = edges[i].Sides[0];
				Edges[count].Triangles[1] = edges[j].Triangles[0];
				Edges[count].Sides[1] = edges[j].Sides[0];
				Edges[count].Vertices[0] = edges[i].Vertices[0];
				Edges[count].Vertices[1] = edges[i].Vertices[1];
				if (Neighbors) {
					VertexNeighbors *a = &Neighbors[Edges[count].Vertices[0]];
					VertexNeighbors *b = &Neighbors[Edges[count].Vertices[1]];
					a->Vertices[a->Count] = Edges[count].Vertices[1];
					a->Count++;
					b->Vertices[b->Count] = Edges[count].Vertices[0];
					b->Count++;
				}
				count++;
			}
		}
	}
	NumEdges = count;
	delete[] used;
	delete[] edges;
}

// 0x0050BFB0
void mcShadowModel::ComputeNormals()
{
	for (int i = 0; i < NumTriangles; i++) {
		Vector4 plane;
		plane.ComputePlane(Vertices[Triangles[i].Vertices[0]], Vertices[Triangles[i].Vertices[1]], Vertices[Triangles[i].Vertices[2]]);
		Triangles[i].Normal.Set(-plane.x, -plane.y, -plane.z);
	}
}

// 0x0050C030
void mcCarShadow::Init(const Vector3 &size)
{
	Unknown006B1244.Identity();
	Size = size;
}

// 0x0050C370
mcShadowModel::~mcShadowModel()
{
	Free();
}

// 0x0050C380
void mcShadowModel::Load(const char *name, bool neighbors)
{
	char buffer[64];
	Stream *stream = ASSETP->Open("model", name, ModelFolder, false, true);
	if (!stream)
		return;
	datTokenizer t(name, stream);
	t.MatchToken("version:");
	t.GetLine(buffer, sizeof(buffer));
	t.MatchToken("verts:");
	NumVertices = t.GetInt();
#line 565 "mcshadow.cpp"
	Vertices = NEW Vector3[NumVertices];
	if (neighbors)
#line 568
		Neighbors = NEW VertexNeighbors[NumVertices];
	t.MatchToken("normals:");
	t.GetLine(buffer, sizeof(buffer));
	t.MatchToken("colors:");
	t.GetLine(buffer, sizeof(buffer));
	t.MatchToken("tex1s:");
	t.GetLine(buffer, sizeof(buffer));
	t.MatchToken("tex2s:");
	t.GetLine(buffer, sizeof(buffer));
	t.MatchToken("tangents:");
	t.GetLine(buffer, sizeof(buffer));
	t.MatchToken("materials:");
	t.GetLine(buffer, sizeof(buffer));
	t.MatchToken("adjuncts:");
	int *adjuncts = (int *)_alloca(t.GetInt() * sizeof(int));
	t.MatchToken("primitives:");
	NumTriangles = t.GetInt();
#line 595
	Triangles = NEW Triangle[NumTriangles];
	t.MatchToken("matrices:");
	t.GetLine(buffer, sizeof(buffer));
	t.MatchToken("reskins:");
	t.GetLine(buffer, sizeof(buffer));
	int i;
	for (i = 0; i < NumVertices; i++) {
		t.MatchToken("v");
		Vertices[i].x = t.GetFloat();
		Vertices[i].y = t.GetFloat();
		Vertices[i].z = t.GetFloat();
		if (Neighbors)
			Neighbors[i].Count = 0;
	}
	do {
		t.GetToken(buffer, sizeof(buffer));
	} while (strcmp(buffer, "packet"));
	int count = t.GetInt();
	t.GetInt();
	t.GetInt();
	t.MatchToken("{");
	for (i = 0; i < count; i++) {
		t.MatchToken("adj");
		adjuncts[i] = t.GetInt();
		t.GetLine(buffer, sizeof(buffer));
	}
	int index;
	for (i = 0; i < NumTriangles; i++) {
		t.MatchToken("tri");
		index = t.GetInt();
		Triangles[i].Vertices[0] = adjuncts[index];
		index = t.GetInt();
		Triangles[i].Vertices[1] = adjuncts[index];
		index = t.GetInt();
		Triangles[i].Vertices[2] = adjuncts[index];
	}
	stream->Close();
	ComputeNormals();
	NumEdges = NumTriangles * 3;
#line 699
	Edges = NEW Edge[NumEdges];
	FindEdges();
}

// 0x0050C780
void mcCarShadow::Draw(int, int, int, const Matrix34 &matrix, const Matrix34 &, Vector3 light, float alpha, float length, bool stencil)
{
	DrawVolume(matrix, light, alpha, length, alpha, stencil);
}

// 0x0050C7C0
void FreeCarShadows()
{
	delete Models[0];
	delete Models[1];
	delete RiderModel;
}
