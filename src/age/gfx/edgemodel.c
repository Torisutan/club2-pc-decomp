// The file name is in the exe.
#include "gfx/edgemodel.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "gfx/dx9pipe.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include <string.h>

enum { MaxBatch = 1023 };

static int VertexCount;									// 0x00858314, of the current batch

// 0x005EA200
gfxPlainModel::~gfxPlainModel()
{
	gfxReleaseModel(Model);
}

// 0x005EA210
bool gfxPlainModel::Load(const char *name)
{
	Model = gfxGetModel(name, 0, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
	return Model != 0;
}

// 0x005EA290
gfxEdgePacket::gfxEdgePacket()
{
	VertexCount = 0;
	TriangleCount = 0;
	EdgeCount = 0;
	Unknown0c = 0;
	Vertices = 0;
	Triangles = 0;
	Edges = 0;
	Unknown1c = 0;
}

// 0x005EA2B0
gfxEdgePacket::~gfxEdgePacket()
{
	delete[] Vertices;
	delete[] Triangles;
	delete[] Edges;
}

// 0x005EA2E0
void gfxEdgePacket::GetNormals(const Vector3 *vertices, Vector3 *normals) const
{
	for (int i = 0; i < TriangleCount; i++) {
		const Triangle &triangle = Triangles[i];
		Vector3 side1, side2;
		side1.Subtract(vertices[triangle.Vertex1], vertices[triangle.Vertex0]);
		side2.Subtract(vertices[triangle.Vertex2], vertices[triangle.Vertex0]);
		normals[i].Cross(side1, side2);
	}
}

// 0x005EA3A0
bool IsFrontFace(const Vector3 &vertex0, const Vector3 &vertex1, const Vector3 &vertex2)
{
	Vector3 side1, side2, normal, direction;
	side1.Subtract(vertex1, vertex0);
	side2.Subtract(vertex2, vertex0);
	normal.Cross(side1, side2);
	const Vector4 &camera = gfxRenderState::GetCamera().d;
	direction.Set(camera.x, camera.y, camera.z);
	direction.Subtract(vertex0);
	if (direction.DotProduct(normal) < 0.0f)
		return true;
	return false;
}

// 0x005EA460
void gfxEdgePacket::GetVertices(const Matrix34 *bones, Vector3 *vertices) const
{
	for (int i = 0; i < VertexCount; i++) {
		vertices->Dot(Vertices[i].Position, bones[Vertices[i].Bone]);
		vertices++;
	}
}

// 0x005EA4F0
void AddTriangle(const Vector3 &vertex0, const Vector3 &vertex1, const Vector3 &vertex2, unsigned int color)
{
	if (!VertexCount)
		vglBegin(gfxTriangles, MaxBatch);
	vglColor(color);
	vgl_VERTEX_VCT1(vertex0);
	vgl_VERTEX_VCT1(vertex1);
	vgl_VERTEX_VCT1(vertex2);
	VertexCount += 3;
	if (VertexCount == MaxBatch) {
		vglEnd();
		VertexCount = 0;
	}
}

// Draws the triangles that are left.
// 0x005EA5F0
void Flush()
{
	if (VertexCount) {
		vglEnd(VertexCount);
		VertexCount = 0;
	}
}

// 0x005EA610
void gfxEdgeModel::ClearShadows()
{
	lpD3DDevice->Clear(0, 0, D3DCLEAR_STENCIL, 0, 1.0f, 0);
}

// 0x005EA630
void gfxEdgeModel::DrawShadows(unsigned int color, bool blend)
{
	gfxSetRenderState(D3DRS_COLORWRITEENABLE, 15);
	gfxSetRenderState(D3DRS_STENCILFUNC, gfxCompareLessEqual);
	gfxSetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
	gfxSetRenderState(D3DRS_STENCILREF, 1);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetCull(gfxCullNone);
	gfxRenderState::SetAlphaBlend(true);
	if (blend)
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	else {
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
		gfxRenderState::SetBlendOp(gfxBlendOpReverseSubtract);
	}

	const gfxViewport::Window &window = gfxPipeline::m_Viewport->CurrentWindow;
	int left = window.X;
	int right = left + window.Width;
	int top = window.Y;
	int bottom = top + window.Height;
	gfxRenderState::SetColor(0);
	vglSetScreenMode(true);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(color);
	vglVertex2i(right, bottom);
	vglVertex2i(right, top);
	vglVertex2i(left, bottom);
	vglVertex2i(left, top);
	vglEnd();
	vglSetScreenMode(false);

	gfxSetRenderState(D3DRS_COLORWRITEENABLE, 15);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetCull(gfxCullClockwise);
	gfxRenderState::SetAlphaBlend(false);
	gfxRenderState::SetBlendOp(gfxBlendOpAdd);
	gfxSetRenderState(D3DRS_STENCILENABLE, TRUE);
	gfxSetRenderState(D3DRS_STENCILFUNC, gfxCompareAlways);
	gfxSetRenderState(D3DRS_STENCILWRITEMASK, 255);
	gfxSetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_ZERO);
}

#line 126
// 0x005EAB70
gfxEdgePacket &gfxEdgePacket::operator=(const gfxEdgePacket &packet)
{
	int i;
	delete[] Vertices;
	Vertices = NEW Vertex[VertexCount = packet.VertexCount];
	for (i = 0; i < VertexCount; i++)
		Vertices[i] = packet.Vertices[i];

	delete[] Triangles;
	Triangles = NEW Triangle[TriangleCount = packet.TriangleCount];
	for (i = 0; i < TriangleCount; i++)
		Triangles[i] = packet.Triangles[i];

	delete[] Edges;
	Edges = NEW Edge[EdgeCount = packet.EdgeCount];
	for (i = 0; i < EdgeCount; i++)
		Edges[i] = packet.Edges[i];
	return *this;
}

// Only calls AddTriangle, but the exe has it, and DrawVolume uses it.
// 0x005EC020
void AddSide(const Vector3 &vertex0, const Vector3 &vertex1, const Vector3 &vertex2, unsigned int color)
{
	AddTriangle(vertex0, vertex1, vertex2, color);
}

#line 88
// 0x005EC030
gfxEdgeModel *gfxEdgeModel::Create(Stream *stream, const char *name)
{
	gfxEdgeModel *model = 0;
	if (stream) {
		// "version: 1" or "version: 2"
		char version[20];
		stream->Read(version, 12);

		if (version[9] == '1') {
			model = NEW gfxEdgeModel;
			datAsciiTokenizer t;
			t.Init(name, stream);
			model->Read(t);
		}
		else if (version[9] == '2') {
			model = NEW gfxEdgeModel;
			datBinTokenizer t;
			t.Init(name, stream);
			model->Read(t);
		}
		else
			Errorf("gfxEdgeModel::Create - '%s' is not an em file", name);
		if (model)
			strcpy(model->Name, name);
	}
	return model;
}

// 0x005EC860
void gfxEdgeModel::DrawVolume(const gfxShadowLight *light, float distance, int boneCount, const Matrix34 *bones, unsigned int frontColor,
	unsigned int backColor, unsigned int frontCapColor, unsigned int backCapColor, bool drawCaps, bool stencil)
{
	if (distance == 0.0f)
		return;

	gfxRenderState::Default();
	if (stencil) {
		gfxSetRenderState(D3DRS_STENCILENABLE, TRUE);
		gfxSetRenderState(D3DRS_STENCILFUNC, gfxCompareAlways);
		gfxSetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_INCR);
		gfxSetRenderState(D3DRS_STENCILREF, 1);
	}
	gfxRenderState::SetZWriteEnable(false);
	if (stencil)
		gfxSetRenderState(D3DRS_COLORWRITEENABLE, 0);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::FUN_005ee8f0(0.0f);
	gfxRenderState::SetCull(gfxCullCounterClockwise);
	if (!stencil) {
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
		gfxRenderState::SetBlendOp(gfxBlendOpReverseSubtract);
	}

	Vector3 vertices[gfxEdgePacket::MaxVertices];
	Vector3 normals[gfxEdgePacket::MaxVertices];
	int i;
	for (i = 0; i < PacketCount; i++) {
		Packets[i].GetVertices(bones, vertices);
		Packets[i].GetNormals(vertices, normals);
		Packets[i].DrawVolume(light, distance, bones, frontColor, backColor, frontCapColor, backCapColor, drawCaps, vertices,
			normals, drawCaps, true, false);
	}

	gfxRenderState::SetCull(gfxCullClockwise);
	if (stencil)
		gfxSetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_DECR);
	else
		gfxRenderState::SetBlendOp(gfxBlendOpAdd);
	// The vertices and normals are those of the last packet: right only if there is one.
	for (i = 0; i < PacketCount; i++)
		Packets[i].DrawVolume(light, distance, bones, frontColor, backColor, frontCapColor, backCapColor, drawCaps, vertices,
			normals, drawCaps, false, true);
}

// 0x005ECAA0
gfxEdgeModel *gfxEdgeModel::Create(const char *name)
{
	Stream *stream = ASSETP->Open(name, "em", false, true);
	gfxEdgeModel *model = Create(stream, name);
	if (stream)
		stream->Close();
	return model;
}

// LINK merged what follows with functions of other files.
// 0x005E26A0
gfxPlainModel::gfxPlainModel()
{
	Model = 0;
}
