// Panes of glass that break into pieces. The file name is in the exe; the names are ours.
#include "mceffects/glass.h"

#include "core/new.h"
#include "data/random.h"
#include "gfx/color.h"
#include "gfx/rstate.h"
#include "mcbanger/banger.h"
#include "mclevel/level.h"
#include "vector/vector4.h"

mcGlassMgr *GLASSMGR;                                    // 0x006B1528
datRandom GlassRandom;                                   // 0x00662E34, so that the pieces of a pane always fly the same way

// 0x0050F4F0
mcGlass *mcGlassMgr::Find(const mcBanger *banger)
{
	for (mcGlass *glass = First; glass; glass = glass->Next) {
		if (glass->Banger == banger)
			return glass;
	}
	return 0;
}

// 0x0050F520
mcGlass::mcGlass(const mcBanger *banger)
{
	Banger = banger;
	Matrix.Set(banger->Matrix);
	Time = 0.0f;
	Matrix.d.y += 1.5f;
}

// 0x00511990
void mcGlass::InitLight()
{
	Vector4 light = LEVEL->FUN_00519330(5, Banger->Matrix.d);
	Color = PackColor((const Vector3 &)light);
}

// 0x00511A00
void mcGlassMgr::Add(const mcBanger *banger)
{
#line 80
	mcGlass *glass = NEW mcGlass(banger);
	glass->Next = First;
	First = glass;
}

// 0x00511A40
void mcGlassMgr::InitLights()
{
	for (mcGlass *glass = First; glass; glass = glass->Next)
		glass->InitLight();
}

// 0x00511A60
void mcGlassMgr::Draw()
{
	bool zWrite = gfxRenderState::GetZWriteEnable();
	bool zCompare = gfxRenderState::GetZCompare() != gfxCompareAlways;
	unsigned char alphaRef = gfxRenderState::GetAlphaRef();
	gfxCompare alphaCompare = gfxRenderState::GetAlphaCompare();
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(true);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetFog(true);
	gfxRenderState::SetAlphaRef(100);
	gfxRenderState::SetAlphaCompare(gfxCompareGreaterEqual);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxCullMode cull = gfxRenderState::GetCull();
	gfxRenderState::SetCull((gfxCullMode)1);
	int seed = GlassRandom.irand();
	for (mcGlass *glass = First; glass; glass = glass->Next)
		glass->Draw();
	GlassRandom.SetSeed(seed);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetCull(cull);
	gfxRenderState::SetTexTransform(0, 0, false, 0, 0);
	gfxRenderState::SetZWriteEnable(zWrite);
	gfxRenderState::SetZCompare(zCompare ? gfxCompareLessEqual : gfxCompareAlways);
	gfxRenderState::SetAlphaRef(alphaRef);
	gfxRenderState::SetAlphaCompare(alphaCompare);
}

// 0x00511B80
void mcGlassMgr::Destroy()
{
	mcGlass *glass = First;
	while (glass) {
		mcGlass *old = glass;
		glass = glass->Next;
		delete old;
	}
	delete GLASSMGR;
	GLASSMGR = 0;
}
