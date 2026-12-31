#ifndef GFX_MODEL_H
#define GFX_MODEL_H

#include "vector/vector3.h"

class gfxShader;

// The class name is from fireboyd78, the other names are ours. Only what other files use is declared.
class gfxModel {
public:
	// Draws each part with its shader. Without shaders, with what is set already.
	void Draw(gfxShader **shaders, int pass);            // 0x005F25F0

	int GetVertexCount() const;                          // 0x005F29A0
	Vector3 &GetVertex(Vector3 &position, int vertex) const;	// 0x005F2A20

	unsigned char ShaderCount;                           // +0x00
	unsigned short RefCount;                             // +0x02
	gfxShader **Shaders;                                 // +0x04
	char Unknown08[0x28];
};

// Loads a model of a folder, or returns the one that is loaded already. fvf: what a vertex has, as in Direct3D. Our names.
gfxModel *gfxGetModel(const char *folder, const char *name, int, unsigned int fvf);	// 0x005F3D30
gfxModel *gfxGetModel(const char *name, int, unsigned int fvf);	// 0x005F3E50, from the folder model
void gfxReleaseModel(gfxModel *model);                   // 0x005F3DB0

// Removes the models that are gone from the table of names. Our name.
void gfxPruneModels();

// Empties that table. Our name.
void gfxResetModelHash();

#endif
