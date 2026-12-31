// Draws polygons vertex by vertex. Names from the Midtown Madness 2 linker map (vgl.obj, rglext.obj), except the ones marked as ours.
#ifndef GFX_VGL_H
#define GFX_VGL_H

class gfxTexture;
struct IDirect3DVertexBuffer9;

enum gfxDrawMode { gfxPoints = 1, gfxLines, gfxLineStrip, gfxTriangles, gfxTriangleStrip, gfxTriangleFan };	// our names

void vglBegin(gfxDrawMode mode, int count);
void vglEnd();
void vglEnd(int count);                                  // draws only the first of the vertices of vglBegin
void vglBindTexture(gfxTexture *texture);

// The format of the next vertices: they go into bufferCount vertex buffers by turns, each with room for vertexCount.
void vglSetFormat(unsigned int fvf, int bufferCount, int vertexCount);
void vglKill();                                          // our name
// The next vglBegin starts a new vertex buffer. Our name.
void vglRestartBuffers();
// Coordinates are pixels until it is turned off again. Our name.
void vglSetScreenMode(bool enable);
void rglWorldIdentity();

extern void (*vglVertex)(float x, float y, float z);

// The next vertex in the vertex buffer. Our names.
struct vglBufferVertex {
	float x, y, z;
	unsigned int Color;
	float s, t;
};
extern vglBufferVertex *vglCurrentVertex;                // 0x0085B2AC

extern unsigned int vglCurrentColor;
extern float vglCurrentS;
extern float vglCurrentT;

// A vertex with a normal, with and without a colour. Our names.
struct vglNormalVertex {
	float x, y, z;
	float nx, ny, nz;
	float s, t;
};
struct vglColorNormalVertex {
	float x, y, z;
	float nx, ny, nz;
	unsigned int Color;
	float s, t;
};

extern int vglCount;

inline void vglTexCoord2f(float s, float t) { vglCurrentS = s; vglCurrentT = t; }
inline void vglVertex3f(float x, float y, float z) { vglVertex(x, y, z); }

inline void vglColor(unsigned int color) { vglCurrentColor = color; }

#endif
