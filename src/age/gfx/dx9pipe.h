// The Direct3D side of gfxPipeline, for the files of this library. The file is dx9pipe.c; lpD3DDevice is a name from fireboyd78 and
// the others are ours.
#ifndef GFX_DX9PIPE_H
#define GFX_DX9PIPE_H

#include "gfx/d3d9.h"

extern IDirect3DDevice9 *lpD3DDevice;

// These work like the methods of the device. What is in D3DPOOL_DEFAULT is made again after the device was lost, so *result must stay
// where it is until gfxReleaseResource.
HRESULT gfxCreateTexture(UINT width, UINT height, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DTexture9 **result);
HRESULT gfxCreateCubeTexture(UINT size, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DCubeTexture9 **result);
HRESULT gfxCreateDepthStencilSurface(UINT width, UINT height, D3DFORMAT format, D3DMULTISAMPLE_TYPE multiSample, IDirect3DSurface9 **result);
HRESULT gfxCreateVertexBuffer(UINT size, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer9 **result);
HRESULT gfxCreateIndexBuffer(UINT size, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DIndexBuffer9 **result);
void gfxReleaseResource(IUnknown *resource);

void gfxSetVertexShader(IDirect3DVertexShader9 *shader);	// 0x005EF3A0, does nothing if it is the current one

#endif
