// Names: gfxRenderState in the Midtown Madness 2 linker map, SetZWriteEnable in mc2hook, mc2hook/age/gfx/rstate.h (MIT).
#ifndef GFX_RSTATE_H
#define GFX_RSTATE_H

#include "vector/matrix44.h"

class Matrix34;
class gfxTexture;

enum gfxBlendSet { gfxBlendNormal = 0 };		// 0 to 18, our name

// D3DCULL and D3DCMPFUNC. Our names.
enum gfxCullMode { gfxCullNone = 1, gfxCullClockwise, gfxCullCounterClockwise };
enum gfxCompare { gfxCompareLessEqual = 4, gfxCompareGreater, gfxCompareAlways = 8 };

class gfxRenderState {
public:
	static void SetBlendSet(gfxBlendSet set, unsigned char alphaRef);
	static gfxBlendSet GetBlendSet() { return BlendSet; }
	static void SetZWriteEnable(bool enable);
	static bool GetZWriteEnable() { return ZWriteEnable; }
	static void SetZCompare(gfxCompare compare);			// our name, for D3DRS_ZFUNC
	static void SetZTestEnable(bool enable) { SetZCompare(enable ? gfxCompareLessEqual : gfxCompareAlways); }	// our name
	static bool GetZTestEnable() { return ZCompare != gfxCompareAlways; }										// our name
	static void SetCull(gfxCullMode mode);					// mc2hook
	static gfxCullMode GetCull() { return Cull; }
	static void SetAlphaRef(unsigned char alphaRef);		// our name, for D3DRS_ALPHAREF
	static unsigned char GetAlphaRef() { return AlphaRef; }
	static void SetAlphaCompare(gfxCompare compare);		// our name, for D3DRS_ALPHAFUNC
	static gfxCompare GetAlphaCompare() { return AlphaCompare; }
	static void SetFog(bool enable);						// our name, for D3DRS_FOGENABLE
	static bool GetFog() { return Fog; }
	static bool GetAlphaBlend() { return AlphaBlend; }
	static gfxCompare GetZCompare() { return ZCompare; }
	static void FUN_005ee8f0(float value);
	static float GetUnknown008583E4() { return Unknown008583E4; }
	static void SetWorld(const Matrix44 &world);			// 0x005EDB30, our name
	static void SetAlphaBlend(bool enable);					// our name, for D3DRS_ALPHABLENDENABLE and D3DRS_ALPHATESTENABLE
	static void SetColorWrite(bool color, bool alpha);		// our name, for D3DRS_COLORWRITEENABLE
	static void SetLighting(bool enable);					// our name, for D3DRS_LIGHTING
	static bool GetLighting() { return Lighting; }

	static void SetTexture(gfxTexture *texture);			// 0x005EE950, our name

	static void SetCamera(const Matrix34 &camera);			// 0x005EE930, mc2hook
	static const Matrix44 &GetCamera() { return sm_Camera; }

private:
	static Matrix44 sm_Camera;
	static gfxBlendSet BlendSet;
	static bool Lighting;
	static bool ZWriteEnable;
	static gfxCompare ZCompare;
	static gfxCullMode Cull;
	static unsigned char AlphaRef;
	static gfxCompare AlphaCompare;
	static bool AlphaBlend;
	static bool Fog;
	static float Unknown008583E4;
};

extern const Matrix44 gfxIdentity;						// 0x00674FD0, our name

#endif
