// Functions of src/age/gfx/model.c that are not exact yet.
#include "gfx/model.h"
#include "gfx/color.h"
#include "gfx/cpv.h"
#include "gfx/dx9pipe.h"
#include "gfx/geometry.h"
#include "gfx/material.h"
#include "gfx/matlib.h"
#include "gfx/shader.h"
#include "gfx/vshaders.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/hash.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/tokenizer.h"
#include "vector/vector2.h"
#include <malloc.h>
#include <string.h>

// If it is set, a part whose material has a name with this end is drawn last.
const char *DAT_0085ae58;
extern int CurrentHeap;
extern int Ps2BoneCount;

// Quantize and ComputeSphere are exact in the whole file, before GetVertexCount. They are static, so they can only go there with Read, which calls them.
// The late fstp st(0) of ComputeSphere is a vector on the x87 stack that is copied (center(sum)) and then scaled.
// Rounds to 1/16.
// 0x005F27F0
static void Quantize(float &value)
{
	value = (int)(value * 16.0f) / 16.0f;
}

// A sphere around the vertices: the centre, and in w the radius. The radius is wrong, as in the original: it is the largest coordinate less the centre.
// 0x005F2810
static void ComputeSphere(const Vector3 *vertices, int count, Vector4 &sphere)
{
	Vector3 sum;
	sum.Zero();
	Vector3 largest(-FLT_MAX, -FLT_MAX, -FLT_MAX);
	for (int i = 0; i < count; i++) {
		sum.Add(vertices[i]);
		Vector3 size;
		size = vertices[i];
		size.Abs(size);
		largest.TakeMax(size);
	}
	Vector3 center(sum);
	center.InvScale((float)count);
	Quantize(center.x);
	Quantize(center.y);
	Quantize(center.z);
	largest.Subtract(center);
	sphere.x = center.x;
	sphere.y = center.y;
	sphere.z = center.z;
	sphere.w = largest.x > largest.y ? (largest.x > largest.z ? largest.x : largest.z) : (largest.y > largest.z ? largest.y : largest.z);
}

// How a material is lit, and the types of its attributes. Our names.
enum { IllumEmit, IllumDiffuse };
enum { AttributeBool, AttributeInt, AttributeFloat, AttributeVector, AttributeString };
enum { D3DFVF_POSITION_MASK_LOW = 0xf };

static inline unsigned int GetTexSetCount(unsigned int fvf) { return fvf >> 8 & 0xf; }

// Frame right (0x2B0), 219 lines left of 1,118, and all of them seem to come from one choice of registers: in the loop over the materials retail keeps
// drawOrders in esi and packetCounts - drawOrders in edi and loads the loader each time, ours has the loader in esi (first real difference:
// mov edi, eax after the allocation of packetCounts). After this loop only the numbers of the stack slots differ.
// What counted: one Vector4 color for the whole function (the frame, and this in ebp), the three swaps written out with their own local.
// About 40 variants: where the loop variables, the buffers, the types and the counts are declared, the copy of the material in a local,
// the test of the name in two steps, ?: for the types. Also without effect: inline helpers for the test of the name,
// the kind of light and the type of an attribute (that one is worse), the two arrays declared before they are allocated.
// The place in the file is before gfxModel::Load.
// 0x005F2C80
bool gfxModel::Read(datBaseTokenizer &t, unsigned int flags, unsigned int fvf, bool binary, int version, gfxShaderLoader *loader)
{
	int heap = CurrentHeap;
	CurrentHeap = gfxModelHeap;

	int vertexCount = (unsigned short)t.MatchInt("verts:");
	int normalCount = (unsigned short)t.MatchInt("normals:");
	int colorCount = t.MatchInt("colors:");
	int tex1Count = t.MatchInt("tex1s:");
	int tex2Count = t.MatchInt("tex2s:");
	if (!fvf) {
		fvf = D3DFVF_XYZ;
		if (normalCount > 1)
			fvf |= D3DFVF_NORMAL;
		if (colorCount > 1)
			fvf |= D3DFVF_DIFFUSE;
		if (tex1Count > 1) {
			if (tex2Count > 1)
				fvf |= D3DFVF_TEX2;
			else
				fvf |= D3DFVF_TEX1;
		}
	}
	if (fvf & D3DFVF_TEX1 && tex2Count > 1) {
		fvf &= ~D3DFVF_TEX1;
		fvf |= D3DFVF_TEX2;
	}
	t.MatchInt("tangents:");
	ShaderCount = t.MatchInt("materials:");
	t.MatchInt("adjuncts:");
	t.MatchInt("primitives:");
	BoneCount = t.MatchInt("matrices:");
	if (BoneCount == 1)
		BoneCount = 0;
	if (version >= 10) {
		if (t.MatchInt("reskins:") <= 1)
			flags |= Unlit;
	}
	Ps2BoneCount = BoneCount;

	EnterStringHeap();
#line 746
	Vector3 *vertices = NEW Vector3[vertexCount];
	Vector4 color;
	for (int i = 0; i < vertexCount; i++)
		t.MatchVector("v", vertices[i]);
#line 750
	Vector3 *normals = NEW Vector3[normalCount];
	for (int i = 0; i < normalCount; i++)
		t.MatchVector("n", normals[i]);
#line 754
	unsigned int *colors = NEW unsigned int[colorCount];
	for (int i = 0; i < colorCount; i++) {
		t.MatchVector("c", color);
		colors[i] = PackColor(color);
	}
#line 769
	Vector2 *tex1s = NEW Vector2[tex1Count];
	for (int i = 0; i < tex1Count; i++)
		t.MatchVector("t1", tex1s[i]);
#line 773
	Vector2 *tex2s = NEW Vector2[tex2Count];
	for (int i = 0; i < tex2Count; i++)
		t.MatchVector("t2", tex2s[i]);
	LeaveStringHeap();

#line 780
	Shaders = flags & NoShaders ? 0 : NEW gfxShader *[ShaderCount];
	EnterStringHeap();
#line 783
	int *packetCounts = NEW int[ShaderCount];
	int *drawOrders = NEW int[ShaderCount];
	LeaveStringHeap();

	for (int i = 0; i < ShaderCount; i++) {
		t.GetDelimiter("mtl");
		char name[128];
		t.GetToken(name, sizeof(name));
		if (Shaders) {
			Shaders[i] = loader->Create(name);
			loader->SetAttribute(Shaders[i], "$name", name);
		}
		t.GetDelimiter("{");
		packetCounts[i] = t.MatchInt("packets:");
		drawOrders[i] = 64;
		if (DAT_0085ae58 && strcmp(name + strlen(name) - strlen(DAT_0085ae58), DAT_0085ae58) == 0)
			drawOrders[i] = 0xffff;
		t.MatchInt("primitives:");
		int textureCount = t.MatchInt("textures:");

		t.GetDelimiter("illum:");
		int illum;
		if (binary)
			illum = t.GetInt();
		else {
			char token[16];
			t.GetToken(token, sizeof(token));
			if (strcmp(token, "emit") == 0)
				illum = IllumEmit;
			else
				illum = strcmp(token, "diffuse") == 0 ? IllumDiffuse : IllumEmit;
		}

		gfxMaterial material;
		if (binary) {
			t.MatchVector("ambient:", material.Ambient);
			t.MatchVector("diffuse:", material.Diffuse);
			t.MatchVector("specular:", material.Specular);
		}
		else {
			t.MatchVector("ambient:", (Vector3 &)material.Ambient);
			t.MatchVector("diffuse:", (Vector3 &)material.Diffuse);
			t.MatchVector("specular:", (Vector3 &)material.Specular);
		}
		material.Diffuse.w = 1.0f;
		if (illum == IllumEmit) {
			material.Emissive = material.Diffuse;
			material.Diffuse.Zero();
		}
		material.Ambient.Zero();

		if (Shaders) {
			loader->SetAttribute(Shaders[i], "$tex0", "none");
			loader->SetAttribute(Shaders[i], "$tex1", "none");
		}
		for (int j = 0; j < textureCount; j++) {
			t.GetDelimiter("texture:");
			if (!binary)
				t.GetInt();
			char texture[64];
			t.GetToken(texture, sizeof(texture));
			if (Shaders)
				loader->SetAttribute(Shaders[i], j ? "$tex1" : "$tex0", texture);
		}

		if (version >= 10) {
			int attributeCount = t.MatchInt("attributes:");
			for (int k = 0; k < attributeCount; k++) {
				int type;
				if (binary)
					type = t.GetInt();
				else {
					char token[32];
					t.GetToken(token, sizeof(token));
					if (strcmp(token, "bool") == 0)
						type = AttributeBool;
					else if (strcmp(token, "int") == 0)
						type = AttributeInt;
					else if (strcmp(token, "float") == 0)
						type = AttributeFloat;
					else
						type = strcmp(token, "vector") == 0 ? AttributeVector : AttributeString;
				}
				char attribute[32];
				t.GetToken(attribute, sizeof(attribute));
				int length = strlen(attribute);
				if (length && attribute[length - 1] == ':')
					attribute[length - 1] = 0;
				if (type == AttributeBool)
					t.GetInt();
				else if (type == AttributeInt) {
					int value = t.GetInt();
					if (stricmp(attribute, "draworder") == 0)
						drawOrders[i] = value;
				}
				else if (type == AttributeFloat) {
					float value = t.GetFloat();
					if (stricmp(attribute, "shininess") == 0)
						material.Power = value;
				}
				else if (type == AttributeVector) {
					Vector4 value;
					t.GetVector(value);
				}
				else if (type == AttributeString) {
					char value[128];
					t.GetToken(value, sizeof(value));
				}
			}
		}
		if (Shaders)
			loader->SetMaterial(Shaders[i], gfxCopyMaterial(material));
		t.GetDelimiter("}");
	}

#line 914
	Geometries = NEW gfxGeometry *[ShaderCount];
	if (fvf & D3DFVF_POSITION_MASK_LOW)
		ComputeSphere(vertices, vertexCount, Sphere);
	for (int i = 0; i < ShaderCount; i++)
		Geometries[i] = gfxGeometry::Create(t, binary ? version : 0, (flags >> 1 & 1) != 0, (flags >> 4 & 1) != 0, packetCounts[i],
			fvf & D3DFVF_POSITION_MASK_LOW ? vertices : 0, fvf & D3DFVF_NORMAL ? normals : 0, fvf & D3DFVF_DIFFUSE ? colors : 0,
			GetTexSetCount(fvf) ? tex1s : 0, GetTexSetCount(fvf) > 1 ? tex2s : 0,
			BoneCount ? (flags & Unlit ? 1 : 3) : 0, 0, 0);

	EnterStringHeap();
	delete[] vertices;
	delete[] normals;
	delete[] colors;
	delete[] tex2s;
	delete[] tex1s;
	delete[] packetCounts;
	LeaveStringHeap();
	t.GetStream()->Close();

	char path[128];
	strcpy(path, t.Name);
	char *model = path + strlen(path);
	while (model > path) {
		if (model[-1] == '.')
			model[-1] = 0;
		else if (model[-1] == '/' || model[-1] == '\\')
			break;
		model--;
	}
	if (Shaders) {
		loader->SetVariable("$model", model);
		loader->SetVariable("$normals", fvf & D3DFVF_NORMAL ? "1" : "0");
		loader->SetVariable("$cpvs", fvf & D3DFVF_DIFFUSE ? "1" : "0");
		int texSets = GetTexSetCount(fvf);
		loader->SetVariable("$texsets", texSets == 2 ? "2" : texSets == 1 ? "1" : "0");
		loader->SetVariable("$skinned", BoneCount ? "1" : "0");
		for (int i = 0; i < ShaderCount; i++) {
			if (flags & NoTextures) {
				FUN_00614ab0(Shaders[i]->Name0);
				Shaders[i]->Name0 = 0;
				FUN_00614ab0(Shaders[i]->Name1);
				Shaders[i]->Name1 = 0;
			}
			else
				loader->LoadTextures(Shaders[i]);
			int order = loader->GetDrawOrder(Shaders[i]);
			if (order)
				drawOrders[i] = order;
		}
		if (!(flags & Instanced)) {
			for (int i = 0; i < ShaderCount; i++) {
				for (int j = i + 1; j < ShaderCount; j++) {
					if (drawOrders[j - 1] > drawOrders[j]) {
						gfxShader *shader = Shaders[j - 1];
						Shaders[j - 1] = Shaders[j];
						Shaders[j] = shader;
						gfxGeometry *geometry = Geometries[j - 1];
						Geometries[j - 1] = Geometries[j];
						Geometries[j] = geometry;
						int order = drawOrders[j - 1];
						drawOrders[j - 1] = drawOrders[j];
						drawOrders[j] = order;
					}
				}
			}
		}
		loader->ClearVariable("$skinned");
		loader->ClearVariable("$texsets");
		loader->ClearVariable("$cpvs");
		loader->ClearVariable("$normals");
		loader->ClearVariable("$model");
	}
	EnterStringHeap();
	delete[] drawOrders;
	LeaveStringHeap();

	gfxGeometry::CreateBuffers(BoneCount || flags & Instanced, false, &VertexBuffer, &IndexBuffer, &Fvf, &Stride);
	if (fvf != Fvf) {
		Warningf("Requested FVF and actual FVF from model do not match - correcting!!!!");
		fvf = Fvf;
	}
	if (flags & Instanced && fvf & D3DFVF_TEX2) {
		VertexShader = 0;
		Declaration = gfxCpvInstanceDeclaration2;
	}
	else if (flags & Instanced) {
		VertexShader = 0;
		Declaration = gfxCpvInstanceDeclaration;
	}
	else if (BoneCount) {
		Declaration = flags & Unlit ? gfxUnlitSkinnedDeclaration : gfxLitSkinned3Declaration;
		VertexShader = flags & Unlit ? gfxLitSkinnedShader : gfxLitSkinned3Shader;
	}
	else {
		VertexShader = 0;
		DeclarationFvf = fvf;
	}
	CurrentHeap = heap;
	return true;
}

// 4 lines differ: retail tests and passes the new object in esi before the constructor call, ours in eax. That is the code for a class with
// an inline constructor that calls 0x005F2520 as its base, but nothing else hints at one. 10 variants (place of the loader, reference,
// other forms of the condition).
// 0x005F3CB0
gfxModel *CreateModel(const char *dir, const char *name, unsigned int flags, unsigned int fvf)
{
#line 1255
	gfxModel *model = NEW gfxModel;
	gfxShaderLoader loader;
	if (model->Load(dir, name, flags, fvf, &loader))
		return model;
	delete model;
	return 0;
}
