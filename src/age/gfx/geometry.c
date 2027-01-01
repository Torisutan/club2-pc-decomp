// For the names see geometry.h. The exe can still make the display lists of the PlayStation 2: they go to a file.
#include "gfx/geometry.h"
#include "gfx/cpv.h"
#include "gfx/dx9pipe.h"
#include "gfx/fvf.h"
#include "gfx/rstate.h"
#include "core/new.h"
#include "data/stream.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"
#include <string.h>

// A copy of the vertices and indices of a packet, until the buffers are made.
struct PacketData {
	PacketData(const void *vertices, int size, const unsigned short *indices, int indexCount, PacketData *next);
	~PacketData() { delete[] Indices; delete[] Vertices; }

	char *Vertices;
	int Size;                                            // bytes
	unsigned short *Indices;
	int IndexCount;
	PacketData *Next;
};

// How AddPs2Packet stores the vertices. Our names.
int Ps2TexCoordBits = 16;                                // 0x006754C8
int gfxGeometryHeap = 8;                                 // 0x006754CC
int Ps2NormalBits = 8;
int Ps2PositionBits = 32;                                // 0x006754D4
int Ps2PositionFraction = 10;
int Ps2BoneCount;                                        // 0x0085B1CC

IDirect3DVertexBuffer9 *gfxModelVertexBuffer;
int Ps2Size;                                             // not static: AddPs2Packet does not move its loads over calls
static int *Ps2Write;
static int TotalVertices;
static int TotalIndices;
static Stream *Ps2File;
int gfxModelBufferCount;
IDirect3DIndexBuffer9 *gfxModelIndexBuffer;
static unsigned int CurrentFvf;
static PacketData *FirstData;
static int *Ps2Start;
static bool WritePs2;
static int *Ps2Sphere;
IDirect3DVertexBuffer9 *gfxCpvBuffer;
static int CpvBufferSize;
int gfxCpvBufferUsed;

inline int gfxPacket::GetPrimitiveCount() const
{
	return Type == D3DPT_TRIANGLESTRIP ? IndexCount - 2 : IndexCount / 3;
}

// 0x005F7720
void gfxGeometry::Draw() const
{
	for (int i = 0; i < PacketCount; i++) {
		const gfxPacket &packet = Packets[i];
		lpD3DDevice->DrawIndexedPrimitive((D3DPRIMITIVETYPE)packet.Type, 0, packet.FirstVertex, packet.VertexCount, packet.FirstIndex,
			packet.GetPrimitiveCount());
	}
}

// 0x005F77A0
const gfxCPVChannel *gfxGeometry::Draw(const gfxCPVChannel *cpv) const
{
	for (int i = 0; i < PacketCount; i++) {
		const gfxPacket &packet = Packets[i];
		lpD3DDevice->DrawIndexedPrimitive((D3DPRIMITIVETYPE)packet.Type, 0, packet.FirstVertex, packet.VertexCount, packet.FirstIndex,
			packet.GetPrimitiveCount());
	}
	return cpv;
}

// 0x005F7820
void gfxGeometry::DrawSkinned(const Matrix34 *matrices) const
{
	for (int i = 0; i < PacketCount; i++) {
		const gfxPacket &packet = Packets[i];
		int count = packet.Matrices[0];
		lpD3DDevice->SetVertexShaderConstantF(4, &gfxRenderState::GetCompositeTranspose().a.x, 4);
		for (int j = 0; j < count; j++) {
			Matrix44 matrix;
			matrix.FromMatrix34(matrices[packet.Matrices[j + 1]]);
			matrix.Transpose();
			lpD3DDevice->SetVertexShaderConstantF(16 + j * 3, &matrix.a.x, 3);
		}
		lpD3DDevice->DrawIndexedPrimitive((D3DPRIMITIVETYPE)packet.Type, 0, packet.FirstVertex, packet.VertexCount, packet.FirstIndex,
			packet.GetPrimitiveCount());
	}
}

// 0x005F7980
void gfxGeometry::BeginPs2(int size, const Vector4 *sphere)
{
	EnterStringHeap();
	Ps2Size = size * 2048;
#line 515
	Ps2Write = Ps2Start = NEW int[Ps2Size];
	LeaveStringHeap();
	*Ps2Write++ = 0;
	*Ps2Write++ = 0;
	if (sphere) {
		*Ps2Write++ = 0x6C010029;
		*(float *)Ps2Write++ = sphere->x;
		*(float *)Ps2Write++ = sphere->y;
		*(float *)Ps2Write++ = sphere->z;
		*(float *)Ps2Write++ = sphere->w;
		*Ps2Write++ = 0x14000002;
		Ps2Sphere = Ps2Start + 3;
	}
	else {
		*Ps2Write++ = 0;
		*Ps2Write++ = 0x14000002;
		Ps2Sphere = 0;
	}
}

// 0x005F7A50
PacketData::PacketData(const void *vertices, int size, const unsigned short *indices, int indexCount, PacketData *next)
#line 573
	: Vertices(NEW char[size]), Size(size), Indices(NEW unsigned short[indexCount]), IndexCount(indexCount), Next(next)
{
	memcpy(Vertices, vertices, size);
	memcpy(Indices, indices, indexCount * sizeof(unsigned short));
}

// 0x005F7AD0
void gfxGeometry::AddPacket(int packet, unsigned int fvf, const void *vertices, unsigned short vertexCount, const unsigned short *indices,
	unsigned short indexCount, int matrixCount, const unsigned char *matrices, bool strip)
{
	int stride = gfxGetVertexSize(fvf);
	VertexCount += vertexCount;
	gfxPacket &p = Packets[packet];
	p.IndexCount = indexCount;
	p.VertexCount = vertexCount;
	p.Type = strip ? D3DPT_TRIANGLESTRIP : D3DPT_TRIANGLELIST;
	p.Fvf = fvf;
	p.Stride = stride;
	p.Flags = 0;
	if (matrixCount) {
#line 737
		p.Matrices = NEW unsigned char[matrixCount + 1];
		p.Matrices[0] = matrixCount;
		for (int i = 0; i < matrixCount; i++)
			p.Matrices[i + 1] = matrices[i];
	}
	else
		p.Matrices = 0;
#line 745
	FirstData = NEW PacketData(vertices, vertexCount * stride, indices, indexCount, FirstData);
	p.FirstVertex = TotalVertices;
	p.FirstIndex = TotalIndices;
	TotalVertices += vertexCount;
	CurrentFvf = fvf;
	TotalIndices += indexCount;
}

// 0x005F88A0
void gfxGeometry::Add(int packet, unsigned int fvf, const void *vertices, unsigned short vertexCount, const unsigned short *indices,
	unsigned short indexCount, int matrixCount, const unsigned char *matrices, bool strip, bool sphere, int weightCount,
	const gfxBoneWeight *weights)
{
	if (WritePs2)
		AddPs2Packet(packet, fvf, vertices, indices, indexCount, matrixCount, matrices, strip, sphere, weightCount, weights);
	if (!WritePs2)
		AddPacket(packet, fvf, vertices, vertexCount, indices, indexCount, matrixCount, matrices, strip);
}

// 0x005F8930
static void EndPs2()
{
	*Ps2Write++ = 0x1000101;
	*Ps2Write++ = 0x11000000;
	while ((int)Ps2Write & 15)
		*Ps2Write++ = 0;
	int size = Ps2Write - Ps2Start;
	Ps2File->WriteInt(&size, 1);
	Ps2File->WriteInt(Ps2Start, size);
	EnterStringHeap();
	delete[] Ps2Start;
	LeaveStringHeap();
	Ps2Write = 0;
	Ps2Start = 0;
}

// 0x005F89E0
gfxPacket *gfxGeometry::EndPackets()
{
	gfxPacket *packet = &Packets[PacketCount - 1];
	packet->Flags |= gfxPacket::Last;
	return packet;
}

// 0x005F8A00
void gfxGeometry::End()
{
	if (WritePs2)
		EndPs2();
	if (!WritePs2)
		EndPackets();
}

// 0x005F8A30
void *gfxPacket::Lock(const gfxModel *) const
{
	void *data = 0;
	gfxModelVertexBuffer->Lock(FirstVertex * Stride, VertexCount * Stride, &data, 0);
	return data;
}

// 0x005F8A70
void gfxPacket::Unlock() const
{
	gfxModelVertexBuffer->Unlock();
}

// 0x00482D30, merged by LINK with others
gfxPacket::gfxPacket()
{
	Matrices = 0;
}

// 0x005F8A80
gfxPacket::~gfxPacket()
{
	delete[] Matrices;
}

// 0x005F8A90
void gfxPacket::Access(void *data, int vertex, unsigned int part, void *buffer, int size, bool write) const
{
	char *address = (char *)data + gfxGetVertexOffset(Fvf, part) + vertex * Stride;
	if (write)
		memcpy(address, buffer, size);
	else
		memcpy(buffer, address, size);
}

// 0x005F8B00
void gfxPacket::Read(void *data, void *buffer, int size, int vertex, unsigned int part) const
{
	Access(data, vertex, part, buffer, size, false);
}

// 0x005F8B30
const gfxPacket *gfxPacket::GetNext() const
{
	return Flags & Last ? 0 : this + 1;
}

// 0x005F8B40
void gfxCreateCpvBuffer(int size)
{
	gfxCreateVertexBuffer(size, D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED, &gfxCpvBuffer);
	CpvBufferSize = size;
	gfxCpvBufferUsed = 0;
}

// 0x005F8B70
void gfxFreeCpvBuffer()
{
	gfxCpvBuffer->Release();
	gfxCpvBuffer = 0;
}

// 0x005F8B90
gfxCPVChannel::gfxCPVChannel()
{
	Offset = gfxCpvBufferUsed;
}

// 0x005F8BA0
void gfxGeometry::DrawSkinned(const Matrix44 *matrices) const
{
	for (int i = 0; i < PacketCount; i++) {
		const gfxPacket &packet = Packets[i];
		int count = packet.Matrices[0];
		lpD3DDevice->SetVertexShaderConstantF(4, &gfxRenderState::GetCompositeTranspose().a.x, 4);
		for (int j = 0; j < count; j++) {
			Matrix44 matrix;
			matrix = matrices[packet.Matrices[j + 1]];
			matrix.Transpose();
			lpD3DDevice->SetVertexShaderConstantF(16 + j * 3, &matrix.a.x, 3);
		}
		lpD3DDevice->DrawIndexedPrimitive((D3DPRIMITIVETYPE)packet.Type, 0, packet.FirstVertex, packet.VertexCount, packet.FirstIndex,
			packet.GetPrimitiveCount());
	}
}

// 0x005F8D40
void gfxGeometry::AllocatePackets(int count)
{
#line 546
	Packets = NEW gfxPacket[count];
	PacketCount = count;
}

// 0x005F8DB0
void gfxGeometry::Begin(int packetCount, const Vector4 *sphere)
{
	if (!WritePs2)
		AllocatePackets(packetCount);
	if (WritePs2)
		BeginPs2(packetCount, sphere);
	VertexCount = 0;
}

// 0x005F8DF0
void gfxGeometry::CreateBuffers(bool software, bool dynamic, IDirect3DVertexBuffer9 **vertexBuffer, IDirect3DIndexBuffer9 **indexBuffer,
	unsigned short *fvf, unsigned short *stride)
{
	DWORD usage = software && !gfxHardwareOnly ? D3DUSAGE_SOFTWAREPROCESSING : 0;
	D3DPOOL pool = dynamic ? D3DPOOL_DEFAULT : D3DPOOL_MANAGED;
	if (dynamic)
		usage |= D3DUSAGE_DYNAMIC;
	*fvf = CurrentFvf;
	*stride = gfxGetVertexSize(CurrentFvf);

	unsigned short *indices;
	gfxCreateIndexBuffer(TotalIndices * sizeof(unsigned short), usage, D3DFMT_INDEX16, pool, indexBuffer);
	(*indexBuffer)->Lock(0, 0, (void **)&indices, 0);
	char *vertices;
	gfxCreateVertexBuffer(TotalVertices * *stride, usage, software ? 0 : CurrentFvf, pool, vertexBuffer);
	gfxModelBufferCount++;
	(*vertexBuffer)->Lock(0, 0, (void **)&vertices, 0);

	while (FirstData) {
		PacketData *next = FirstData->Next;
		TotalVertices -= FirstData->Size / *stride;
		TotalIndices -= FirstData->IndexCount;
		memcpy(vertices + TotalVertices * *stride, FirstData->Vertices, FirstData->Size);
		unsigned short *dest = indices + TotalIndices;
		const unsigned short *source = FirstData->Indices;
		for (int i = FirstData->IndexCount; i; i--)
			*dest++ = *source++ + TotalVertices;
		delete FirstData;
		FirstData = next;
	}

	(*vertexBuffer)->Unlock();
	(*indexBuffer)->Unlock();
}

// 0x005F9A30
void gfxGeometry::ReadVertex(void *buffer, int size, int vertex, unsigned int part, const gfxModel *model) const
{
	const gfxPacket *packet = GetFirstPacket();
	while (vertex >= packet->VertexCount) {
		vertex -= packet->VertexCount;
		packet = packet->GetNext();
	}
	void *data = packet->Lock(model);
	packet->Read(data, buffer, size, vertex, part);
	packet->Unlock();
}

// 0x005F9A90
void gfxCPVChannel::Release()
{
	delete this;
}

// 0x005F9AA0
gfxGeometry::~gfxGeometry()
{
	delete[] Packets;
}

// 0x005D82A0
const gfxPacket *gfxGeometry::GetFirstPacket() const
{
	return Packets;
}
