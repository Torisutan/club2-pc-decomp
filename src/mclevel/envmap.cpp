// The file name and the class name are in the exe. See envmap.h for the other names.
#include "mclevel/envmap.h"

#include "core/new.h"
#include "core/output.h"
#include "data/string.h"
#include "gfx/cubemap.h"
#include "gfx/draw.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mclevel/cullable.h"
#include "mclevel/glows.h"
#include "vector/matrix44.h"

static bool Redraw = true;                               // 0x00662E74, all sides are drawn once

// 0x00521FE0
void mcEnvMap::Init()
{
	Redraw = true;
	Stealth = gfxGetTexture("fx_stealth", 1, 0);
#line 57
	CubeMap = NEW gfxCubeMap;
	Glow = gfxGetTexture("fx_glowstar", 1, 0);
	CubeMap->Init(Size, 0.1f, 500.0f);
}

// 0x00522050
void mcEnvMap::LoadTextures()
{
	char name[64];
	formatf(name, sizeof(name), "fx_envmapbk_%s_%s", TimeOfDayNames[CurrentRace.TimeOfDay], WeatherNames[CurrentRace.Weather]);
	Background = gfxGetTexture(name, 1, 0);
}

// 0x005220A0
void mcEnvMap::Free()
{
	if (Background) {
		gfxReleaseTexture(Background);
		Background = 0;
	}
}

// 0x005220C0
void mcEnvMap::RestoreFog()
{
	gfxRenderState::SetFog(Fog);
}

// 0x00522890
void mcEnvMap::SetTexture(int stage, int distorted)
{
	if (distorted)
		gfxRenderState::SetTexture(stage, Stealth);
	else
		CubeMap->SetTexture(stage);
}

// 0x005228C0
void mcEnvMap::AddObject(int unknown, gfxModel *model, const gfxCPVChannel *cpvs, const Matrix34 &matrix, mcCullable *object)
{
	if (Position && NumObjects < MAX_OBJECTS) {
		Objects[NumObjects].Distance = Position->Dist(object->GetCenter());
		Objects[NumObjects].Matrix = matrix;
		Objects[NumObjects].Model = model;
		Objects[NumObjects].Cpvs = cpvs;
		Objects[NumObjects].Unknown3C = unknown;
		Objects[NumObjects].Cullable = object;
		NumObjects++;
	}
}

// 0x00522990
mcEnvMap::mcEnvMap()
{
	Background = 0;
	Stealth = 0;
	CubeMap = 0;
	Glow = 0;
	Position = 0;
	NumObjects = 0;
	Fog = false;
	Unknown442D = false;
	Unknown4420 = 0.5f;
	Size = 128;
}

// 0x005229E0
const char *mcEnvMap::GetDirName()
{
	return "tune/envmap";
}

// 0x00522A00
void mcEnvMap::FreeTextures()
{
	if (Stealth) {
		gfxReleaseTexture(Stealth);
		Stealth = 0;
	}
	if (CubeMap) {
		delete CubeMap;
		CubeMap = 0;
	}
	if (Glow) {
		gfxReleaseTexture(Glow);
		Glow = 0;
	}
	Position = 0;
}

// 0x00522A60
void mcEnvMap::DrawBackground(const Matrix44 &camera, int side)
{
	int right, bottom;
	if (Background) {
		right = Background->Width - 1;
		bottom = Background->Height - 1;
		gfxRenderState::SetTexture(Background);
	} else {
		right = 0;
		bottom = 0;
		gfxRenderState::SetTexture(0);
	}
	CubeMap->BeginSide(camera, side);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxDrawRect(0, 0, Size, Size, 1, bottom, right, 1, 0xffffffff, 0, 0, 1.0f);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
}

// 0x00522AE0
mcEnvMap::~mcEnvMap()
{
	Free();
	FreeTextures();
}

// 0x00522B00
void mcEnvMap::Update()
{
	Fog = gfxRenderState::GetFog();
	gfxRenderState::SetFog(false);
	CubeMap->Begin();
	if (Background)
		gfxRenderState::SetTexture(Background);
	else
		gfxRenderState::SetTexture(0);
	if (Redraw) {
		for (int side = 0; side < gfxCubeMap::SideCount; side++)
			DrawBackground(gfxRenderState::GetCamera(), side);
		Redraw = false;
	} else {
		for (int side = gfxFrameCount % 2; side < gfxCubeMap::SideCount; side += 2)
			DrawBackground(gfxRenderState::GetCamera(), side);
	}
	CubeMap->End();
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcEnvMap::FUN_005c3560()
{
}
