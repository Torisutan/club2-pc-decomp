// The exe has the name dx9pipe.c (0x005F1170). This is only the start of the file: gfxPipeline goes on at 0x005F00B0. It has the
// place of d3dpipe.obj in the Midtown Madness 2 linker map, where BeginFrame, Clear, ClearRect, Blit2D, BlitText, CopyBitmap,
// SetRenderTarget and the members m_ and OrthoVP come from. The others are our names.
#include "gfx/dx9pipe.h"
#include "gfx/bitmap.h"
#include "gfx/draw.h"
#include "gfx/mipchain.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "vector/vector4.h"

D3DPRESENT_PARAMETERS presentationParameters;			// name from fireboyd78
int gfxPipeline::m_iScreenWidth;
int gfxCurrentMode;
IDirect3DSurface9 *gfxBackBuffer;
IDirect3DPixelShader9 *gfxPixelShader;
IDirect3DSurface9 *gfxDepthBuffer;
gfxCachedState gfxRenderStates[210];
int gfxPipeline::m_iScreenHeight;
DWORD gfxSamplerStates[8][14];
IDirect3DVertexShader9 *gfxVertexShader;
gfxAdapter *gfxAdapters;
DWORD gfxTextureStageStates[8][33];

// With frame blending each frame is drawn to a texture. These two change places at the end of each frame.
IDirect3DTexture9 *gfxFrameTexture;						// 0x0085ADC8
IDirect3DTexture9 *gfxLastFrameTexture;					// 0x0085ADCC

// How large a pixel of gfxFrameTexture is.
extern float gfxFrameTexelWidth;						// 0x0085AE4C
extern float gfxFrameTexelHeight;						// 0x0085AE50

// 0x005EF300
bool gfxPipeline::Begin()
{
	gfxRenderState::Default();
	VP = CreateViewport();
	VP->SetScreenOrtho();
	OrthoVP = CreateViewport();
	vglSetFormat(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1, 2, 1024);
	return true;
}

// 0x005EF340
HRESULT gfxCreateVertexDeclaration(const D3DVERTEXELEMENT9 *elements, IDirect3DVertexDeclaration9 **result)
{
	return lpD3DDevice->CreateVertexDeclaration(elements, result);
}

// 0x005EF360
HRESULT gfxCreateVertexShader(const DWORD *function, IDirect3DVertexShader9 **result)
{
	return lpD3DDevice->CreateVertexShader(function, result);
}

// 0x005EF380
int gfxReleaseShader(IUnknown *shader)
{
	return shader ? shader->Release() : 0;
}

// 0x005EF3A0
void gfxSetVertexShader(IDirect3DVertexShader9 *shader)
{
	if (shader != gfxVertexShader) {
		lpD3DDevice->SetVertexShader(shader);
		gfxVertexShader = shader;
	}
}

// 0x005EF3D0
HRESULT gfxCreatePixelShader(const DWORD *function, IDirect3DPixelShader9 **result)
{
	return lpD3DDevice->CreatePixelShader(function, result);
}

// 0x005EF3F0
HRESULT gfxSetPixelShader(IDirect3DPixelShader9 *shader)
{
	if (shader != gfxPixelShader) {
		gfxPixelShader = shader;
		return lpD3DDevice->SetPixelShader(shader);
	}
	return D3D_OK;
}

// 0x005EF420
void gfxPipeline::BeginFrame()
{
	lpD3DDevice->BeginScene();
	if (!m_RenderTarget) {
		ForceSetViewport(OrthoVP);
		gfxRenderState::Default();
	}
}

// 0x005EF450
void gfxPipeline::Clear(unsigned int flags, unsigned int color, float z, unsigned int stencil)
{
	if (flags) {
		if (m_ZDepth == 32)
			flags |= D3DCLEAR_STENCIL;
		lpD3DDevice->Clear(0, 0, flags, color, z, stencil);
	}
}

// 0x005EF490
void gfxPipeline::ClearRect(int x, int y, int width, int height, unsigned int color, float z)
{
	D3DRECT rect;
	rect.x1 = x;
	rect.x2 = x + width;
	rect.y1 = y;
	rect.y2 = y + height;
	lpD3DDevice->Clear(1, &rect, D3DCLEAR_TARGET, color, z, 0);
}

// 0x005EF4E0
void gfxPipeline::Blit2D(const Vector4 &position, const unsigned short *places, const unsigned char *texels, int count, unsigned int color)
{
	float texelWidth = 0.0f;
	float texelHeight = 0.0f;
	float left = position.x - 0.5f;
	float top = position.y - 0.5f;
	if (gfxRenderState::GetTexture()) {
		texelWidth = 1.0f / gfxRenderState::GetTexture()->Width;
		texelHeight = 1.0f / gfxRenderState::GetTexture()->Height;
	}
	gfxRenderState::SetClipping(false);
	gfxSetVertexShader(0);
	lpD3DDevice->SetFVF(gfxScreenVertex::Format);

	gfxScreenVertex vertices[4];
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = position.z * 0.99999f;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = color;
	vertices[0].Specular = vertices[1].Specular = vertices[2].Specular = vertices[3].Specular = 0xFFFFFFFF;
	while (count--) {
		vertices[0].X = left + places[0];
		vertices[0].Y = top + places[1];
		vertices[0].U = texels[0] * texelWidth;
		vertices[0].V = texels[1] * texelHeight;
		vertices[1].X = vertices[0].X;
		vertices[1].Y = vertices[0].Y + texels[3];
		vertices[1].U = vertices[0].U;
		vertices[1].V = (texels[1] + texels[3]) * texelHeight;
		vertices[2].X = vertices[0].X + texels[2];
		vertices[2].Y = vertices[0].Y;
		vertices[2].U = (texels[0] + texels[2]) * texelWidth;
		vertices[2].V = vertices[0].V;
		vertices[3].X = vertices[2].X;
		vertices[3].Y = vertices[1].Y;
		vertices[3].U = vertices[2].U;
		vertices[3].V = vertices[1].V;
		lpD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(gfxScreenVertex));
		places += 2;
		texels += 4;
	}
	gfxRenderState::SetClipping(true);
}

// 0x005EF720
void gfxDrawRect(int left, int top, int right, int bottom, int textureLeft, int textureTop, int textureRight, int textureBottom,
	unsigned int color, int, int, float z)
{
	float texelWidth, texelHeight;
	float x = left - 0.5f;
	float y = top - 0.5f;
	if (gfxRenderState::GetTexture()) {
		texelWidth = 1.0f / gfxRenderState::GetTexture()->Width;
		texelHeight = 1.0f / gfxRenderState::GetTexture()->Height;
	}
	else {
		texelWidth = gfxFrameTexelWidth;
		texelHeight = gfxFrameTexelHeight;
	}
	gfxRenderState::SetClipping(false);
	gfxSetVertexShader(0);
	lpD3DDevice->SetFVF(gfxScreenVertex::Format);

	gfxScreenVertex vertices[4];
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = z;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = color;
	vertices[0].Specular = vertices[1].Specular = vertices[2].Specular = vertices[3].Specular = 0xFFFFFFFF;
	vertices[0].X = x;
	vertices[0].Y = y;
	vertices[0].U = textureLeft * texelWidth;
	vertices[0].V = textureTop * texelHeight;
	vertices[1].X = vertices[0].X;
	vertices[1].Y = bottom - 0.5f;
	vertices[1].U = vertices[0].U;
	vertices[1].V = textureBottom * texelHeight;
	vertices[2].X = right - 0.5f;
	vertices[2].Y = vertices[0].Y;
	vertices[2].U = textureRight * texelWidth;
	vertices[2].V = vertices[0].V;
	vertices[3].X = vertices[2].X;
	vertices[3].Y = vertices[1].Y;
	vertices[3].U = vertices[2].U;
	vertices[3].V = vertices[1].V;
	lpD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(gfxScreenVertex));
	gfxRenderState::SetClipping(true);
}

// 0x005EF900
void gfxPipeline::BlitText(const Vector4 &position, const short *places, const unsigned char *texels, int count, unsigned int color, bool smooth)
{
	float texelWidth = 0.0f;
	float texelHeight = 0.0f;
	float left = position.x - 0.5f;
	float top = position.y - 0.5f;
	if (gfxRenderState::GetTexture()) {
		texelWidth = 1.0f / gfxRenderState::GetTexture()->Width;
		texelHeight = 1.0f / gfxRenderState::GetTexture()->Height;
	}
	float insetLeft = 0.0f;
	float insetRight = 0.0f;
	if (smooth) {
		insetLeft = 0.5f;
		insetRight = 0.33f;
	}
	gfxRenderState::SetClipping(false);
	gfxSetVertexShader(0);
	lpD3DDevice->SetFVF(gfxScreenVertex::Format);

	gfxScreenVertex vertices[4];
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = position.z * 0.99999f;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = color;
	vertices[0].Specular = vertices[1].Specular = vertices[2].Specular = vertices[3].Specular = 0xFFFFFFFF;
	while (count--) {
		float width = places[2] * (1.0f / 16.0f);
		float height = places[3] * (1.0f / 16.0f);
		vertices[0].X = places[0] * (1.0f / 16.0f) + left;
		vertices[0].Y = places[1] * (1.0f / 16.0f) + top;
		vertices[0].U = (texels[0] + insetLeft) * texelWidth;
		vertices[0].V = (texels[1] + insetLeft) * texelHeight;
		vertices[1].X = vertices[0].X;
		vertices[1].Y = vertices[0].Y + height;
		vertices[1].U = vertices[0].U;
		vertices[1].V = (texels[1] + texels[3] - insetRight) * texelHeight;
		vertices[2].X = vertices[0].X + width;
		vertices[2].Y = vertices[0].Y;
		vertices[2].U = (texels[0] + texels[2] - insetRight) * texelWidth;
		vertices[2].V = vertices[0].V;
		vertices[3].X = vertices[2].X;
		vertices[3].Y = vertices[1].Y;
		vertices[3].U = vertices[2].U;
		vertices[3].V = vertices[1].V;
		lpD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(gfxScreenVertex));
		places += 4;
		texels += 4;
	}
	gfxRenderState::SetClipping(true);
}

// 0x005EFBA0
void gfxPipeline::CopyBitmap(int x, int y, gfxBitmap *bitmap)
{
	RECT source = { 0, 0, bitmap->Width, bitmap->Height };
	POINT dest = { x, y };
	if (gfxFrameTexture) {
		IDirect3DSurface9 *surface;
		gfxFrameTexture->GetSurfaceLevel(0, &surface);
		lpD3DDevice->UpdateSurface(bitmap->Surface, &source, surface, &dest);
		surface->Release();
	}
	else
		lpD3DDevice->UpdateSurface(bitmap->Surface, &source, gfxBackBuffer, &dest);
}

// 0x005EFC40
bool gfxPipeline::SetRenderTarget(const gfxTexture *target, const gfxTexture *depth, int)
{
	if (target) {
		IDirect3DTexture9 *texture = target->MipChain->Texture;
		IDirect3DSurface9 *surface = 0;
		texture->GetSurfaceLevel(0, &surface);
		IDirect3DSurface9 *depthSurface = gfxDepthBuffer;
		if (depth)
			depthSurface = (IDirect3DSurface9 *)depth->MipChain->Texture;
		lpD3DDevice->SetRenderTarget(0, surface);
		lpD3DDevice->SetDepthStencilSurface(depthSurface);
		surface->Release();
		m_iWidth = target->Width;
		m_fWidth = m_iWidth;
		m_iHeight = target->Height;
		m_fHeight = m_iHeight;
	}
	else {
		if (gfxFrameTexture) {
			IDirect3DSurface9 *surface;
			gfxFrameTexture->GetSurfaceLevel(0, &surface);
			lpD3DDevice->SetRenderTarget(0, surface);
			surface->Release();
		}
		else
			lpD3DDevice->SetRenderTarget(0, gfxBackBuffer);
		lpD3DDevice->SetDepthStencilSurface(gfxDepthBuffer);
		m_iWidth = m_iScreenWidth;
		m_fWidth = m_iScreenWidth;
		m_iHeight = m_iScreenHeight;
		m_fHeight = m_iScreenHeight;
	}
	m_RenderTarget = target;
	m_DepthTarget = depth;
	m_Viewport->ResetWindow();
	return true;
}

// 0x005EFD90
void gfxCopyFrameToScreen()
{
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	lpD3DDevice->SetTexture(0, gfxFrameTexture);
	gfxSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	gfxSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	gfxSetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	gfxSetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
	gfxSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
	gfxSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
	gfxSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
	lpD3DDevice->SetRenderTarget(0, gfxBackBuffer);
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);

	float width = gfxPipeline::m_iWidth;
	float height = gfxPipeline::m_iHeight;
	gfxRenderState::SetClipping(false);
	gfxSetVertexShader(0);
	lpD3DDevice->SetFVF(gfxScreenVertex::Format);

	gfxScreenVertex vertices[4];
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = 0xFFFFFFFF;
	vertices[0].Specular = vertices[1].Specular = vertices[2].Specular = vertices[3].Specular = 0xFFFFFFFF;
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = 0.0f;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].X = -0.5f;
	vertices[0].Y = -0.5f;
	vertices[0].U = 0.0f;
	vertices[0].V = 0.0f;
	vertices[1].X = -0.5f;
	vertices[1].Y = height - 0.5f;
	vertices[1].U = 0.0f;
	vertices[1].V = 1.0f;
	vertices[2].X = width - 0.5f;
	vertices[2].Y = -0.5f;
	vertices[2].U = 1.0f;
	vertices[2].V = 0.0f;
	vertices[3].X = width - 0.5f;
	vertices[3].Y = height - 0.5f;
	vertices[3].U = 1.0f;
	vertices[3].V = 1.0f;
	lpD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(gfxScreenVertex));
	gfxRenderState::SetClipping(true);
	gfxPipeline::SetRenderTarget(0, 0, 0);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(true);
}

// 0x005F0090
IDirect3DTexture9 *gfxGetFrameTexture()
{
	return gfxFrameTexture;
}

// 0x005F00A0
IDirect3DTexture9 *gfxGetLastFrameTexture()
{
	return gfxLastFrameTexture;
}
