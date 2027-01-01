// For the names see model.h. The file name is in the exe.
#include "gfx/model.h"
#include "gfx/cpv.h"
#include "gfx/dx9pipe.h"
#include "gfx/geometry.h"
#include "gfx/shader.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/hash.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include <malloc.h>
#include <string.h>

void (*gfxModelBindHook)(int fvf);
static HashTable ModelHash(0);
int gfxModelHeap = 2;									// 0x0067552C
const char *ModelFolder = "mod";							// also the extension of the files

// 0x005F2520
gfxModel::gfxModel()
{
	ShaderCount = 0;
	Geometries = 0;
	Shaders = 0;
	VertexBuffer = 0;
	IndexBuffer = 0;
	RefCount = 1;
}

// 0x005F2540
void gfxModel::Bind(bool set) const
{
	if (set) {
		if (gfxModelBindHook)
			gfxModelBindHook(Fvf);
		else if (DeclarationFvf != Fvf) {
			gfxSetVertexShader(VertexShader);
			lpD3DDevice->SetVertexDeclaration(Declaration);
		}
		else {
			gfxSetVertexShader(0);
			lpD3DDevice->SetFVF(Fvf);
		}
		lpD3DDevice->SetStreamSource(0, VertexBuffer, 0, Stride);
	}
	gfxModelVertexBuffer = VertexBuffer;
	gfxModelIndexBuffer = IndexBuffer;
	if (set)
		lpD3DDevice->SetIndices(IndexBuffer);
}

// 0x005F25F0
void gfxModel::Draw(gfxShader **shaders, int pass)
{
	Bind(true);
	for (int i = 0; i < ShaderCount; i++) {
		if (!shaders || shaders[i]->Begin(pass)) {
			Geometries[i]->Draw();
			if (shaders)
				shaders[i]->End();
		}
	}
}

// 0x005F2650
void gfxModel::Draw(const gfxCPVChannel *cpv, gfxShader **shaders, int pass)
{
	Bind(true);
	lpD3DDevice->SetStreamSource(1, gfxCpvBuffer, cpv->Offset, sizeof(unsigned int));
	for (int i = 0; i < ShaderCount; i++) {
		if (!shaders || shaders[i]->Begin(pass)) {
			cpv = Geometries[i]->Draw(cpv);
			if (shaders)
				shaders[i]->End();
		}
	}
}

// 0x005F26D0
void gfxModel::Draw(const Matrix44 *bones, gfxShader **shaders, int pass)
{
	if (!gfxHardwareOnly)
		lpD3DDevice->SetSoftwareVertexProcessing(TRUE);
	Bind(true);
	for (int i = 0; i < ShaderCount; i++) {
		if (!shaders || shaders[i]->Begin(pass)) {
			Geometries[i]->DrawSkinned(bones);
			if (shaders)
				shaders[i]->End();
		}
	}
	if (!gfxHardwareOnly)
		lpD3DDevice->SetSoftwareVertexProcessing(FALSE);
}

// 0x005F2760
void gfxModel::Draw(const Matrix34 *bones, gfxShader **shaders, int pass)
{
	if (!gfxHardwareOnly)
		lpD3DDevice->SetSoftwareVertexProcessing(TRUE);
	Bind(true);
	for (int i = 0; i < ShaderCount; i++) {
		if (!shaders || shaders[i]->Begin(pass)) {
			Geometries[i]->DrawSkinned(bones);
			if (shaders)
				shaders[i]->End();
		}
	}
	if (!gfxHardwareOnly)
		lpD3DDevice->SetSoftwareVertexProcessing(FALSE);
}

// 0x005F29A0
int gfxModel::GetVertexCount() const
{
	int count = 0;
	for (int i = 0; i < ShaderCount; i++)
		count += Geometries[i]->VertexCount;
	return count;
}

// 0x005F29C0
void gfxModel::ReadVertex(void *buffer, int size, int vertex, unsigned int part) const
{
	Bind(false);
	for (int i = 0; i < ShaderCount; i++) {
		if (vertex < Geometries[i]->VertexCount) {
			Geometries[i]->ReadVertex(buffer, size, vertex, part, this);
			return;
		}
		vertex -= Geometries[i]->VertexCount;
	}
}

// 0x005F2A20
Vector3 &gfxModel::GetVertex(Vector3 &position, int vertex) const
{
	ReadVertex(&position, sizeof(position), vertex, D3DFVF_XYZ);
	return position;
}

// 0x005F2A40
void gfxResetModelHash()
{
	ModelHash.Init(101);
}

// 0x005F2A60
void gfxPruneModels()
{
	int count = ModelHash.FUN_00612770(0);
	if (count)
		Displayf("Pruned %d null entries from gfxModel hashtable", count);
}

// The colours in the file are in blocks, those of the last one come first in the buffer.
struct CpvBlock {
	int Count;
	CpvBlock *Next;
	unsigned int Colors[1];
};

// 0x005F2A80
gfxCPVChannel *gfxCPVChannel::Load(const char *dir, const char *name, const gfxModel *)
{
	Stream *file = ASSETP->Open(dir, name, "xbcpv", false, true);
	if (!file)
		return 0;
	unsigned int value;
	file->ReadInt(&value, 1);
	if (value != MAKE_MAGIC('C', 'P', 'V', '1')) {
		Errorf("gfxCPVChannel::Load(%s/%s) - bad version", dir, name);
		file->Close();
		return 0;
	}
	file->ReadInt(&value, 1);
	int total = 0;
	CpvBlock *first = 0;
	for (unsigned int i = 0; i < value; i++) {
		int count;
		file->ReadInt(&count, 1);
		total += count;
		CpvBlock *block = (CpvBlock *)alloca(count * sizeof(unsigned int) + 8);
		block->Count = count;
		block->Next = first;
		first = block;
		file->ReadInt(block->Colors, count);
	}
#line 1630
	gfxCPVChannel *channel = NEW gfxCPVChannel;
	char *data;
	gfxCpvBuffer->Lock(0, 0, (void **)&data, 0);
	while (first) {
		CpvBlock *next = first->Next;
		total -= first->Count;
		memcpy(data + channel->Offset + total * sizeof(unsigned int), first->Colors, first->Count * sizeof(unsigned int));
		gfxCpvBufferUsed += first->Count * sizeof(unsigned int);
		first = next;
	}
	gfxCpvBuffer->Unlock();
	file->Close();
	return channel;
}

// 0x005F2BF0
gfxModel::~gfxModel()
{
	for (int i = 0; i < ShaderCount; i++) {
		delete Shaders[i];
		delete Geometries[i];
	}
	delete[] Geometries;
	delete[] Shaders;
	if (VertexBuffer) {
		gfxReleaseResource(VertexBuffer);
		gfxModelBufferCount--;
	}
	if (IndexBuffer)
		gfxReleaseResource(IndexBuffer);
}

// 0x005F3AC0
bool gfxModel::Load(const char *dir, const char *name, unsigned int flags, unsigned int fvf, gfxShaderLoader *loader)
{
	Stream *file = ASSETP->Open(dir, name, ModelFolder, (flags & Binary) != 0, true);
	if (!file)
		return false;
	char header[14];
	file->Read(header, sizeof(header));
	header[13] = 0;
	if (memcmp(header, "version: 2.1", 12) == 0) {
		datBinTokenizer t;
		t.Init(name, file);
		return Read(t, flags, fvf, true, 10 + header[12] - '0', loader);
	}
	else if (strcmp(header, "version: 2.00") == 0) {
		datBinTokenizer t;
		t.Init(name, file);
		return Read(t, flags, fvf, true, 1, loader);
	}
	else if (strcmp(header, "version: 1.10") == 0) {
		datAsciiTokenizer t;
		t.Init(name, file);
		return Read(t, flags, fvf, false, 10, loader);
	}
	else {
		datAsciiTokenizer t;
		t.Init(name, file);
		return Read(t, flags, fvf, false, 0, loader);
	}
}

// 0x005F3C80
int gfxModel::Release()
{
	if (--RefCount == 0) {
		delete this;
		return 0;
	}
	return RefCount;
}

gfxModel *CreateModel(const char *dir, const char *name, unsigned int flags, unsigned int fvf);	// 0x005F3CB0, our name

// 0x005F3D30
gfxModel *gfxGetModel(const char *folder, const char *name, int flags, unsigned int fvf)
{
	gfxModel *model = 0;
	model = (gfxModel *)FUN_00614ef0(name, MAKE_MAGIC('M', 'O', 'D', '0'));
	if (!model) {
		if (!ModelHash.Access(name, (const void **)&model)) {
			model = CreateModel(folder, name, flags, fvf);
			ModelHash.Insert(name, model);
		}
		else if (model)
			model->RefCount++;
	}
	return model;
}

// 0x005F3DB0
void gfxReleaseModel(gfxModel *model)
{
	if (!model)
		return;
	if (model->RefCount > 15000 && model->RefCount < 25000)
		return;
	HashPosition position;
	if (ModelHash.GetFirstEntry(position)) {
		do {
			if (position.Data == model) {
				if (model->Release() == 0)
					ModelHash.Delete(position.Name);
				return;
			}
		} while (ModelHash.GetNextEntry(position));
	}
	Warningf("Failed to find model %p", model);
	if (--model->RefCount == 0)
		delete model;
}

// 0x005F3E50
gfxModel *gfxGetModel(const char *name, int flags, unsigned int fvf)
{
	return gfxGetModel("model", name, flags, fvf);
}
