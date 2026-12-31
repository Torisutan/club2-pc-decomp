// Not exact. SetColor: retail adds the start of the range in both branches of Wrap, here after they meet. RenderIcon: the same code, but
// registers and the order of some loads differ where the state is saved, and where the camera looks down at LookAtHeight.
// The rest of the file is in src/mcui/vehicle3d.c.
#include "mcui/vehicle3d.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/cubemap.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/dx9pipe.h"
#include "gfx/light.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/mcdata.h"
#include "mcui/asyncio.h"
#include "mcui/smoke.h"
#include "snd_control/bank.h"
#include "snd_control/control.h"
#include "ui/base.h"
#include "ui/master.h"
#include "ui/string.h"

// Goes round in the range. The name is ours.
inline int Wrap(int a, int low, int high)
{
	if (high == low)
		return low;
	if (high < low)
		return a;
	if (a < low)
		return (a - low) % (high - low + 1) + high + 1;
	return (a - low) % (high - low + 1) + low;
}

// 0x004574E0
void mcUiVehicle3d::SetColor(int color)
{
	color = Wrap(color, 0, GetColorCount() - 1);
	if (color < 0)
		color = 0;
	Color = color;
}

inline void DrawModels(const mcUiVehicleModels *models)
{
	if (models->Body)
		models->Body->Draw(models->Body->Shaders, 0);
	if (models->Wheels)
		models->Wheels->Draw(models->Wheels->Shaders, 0);
}

// 0x00458670
void mcUiVehicle3d::RenderIcon(int icon, float alpha, bool current)
{
	VehicleId &vehicle = Vehicles[icon];
	DisplayType &type = DisplayTypes[vehicle.DisplayTypeIdx];

	gfxBlendSet lastBlendSet = gfxRenderState::GetBlendSet();
	bool lastZWrite = gfxRenderState::GetZWriteEnable();
	bool lastZTest = gfxRenderState::GetZTestEnable();
	gfxCullMode lastCull = gfxRenderState::GetCull();
	bool lastLight = gfxRenderState::IsLightEnabled(1);
	gfxViewport *lastViewport = gfxPipeline::m_Viewport;
	bool lastLighting = gfxRenderState::GetLighting();
	Matrix44 lastCamera;
	lastCamera = gfxRenderState::GetCamera();
	uiRef<uiWidget> smoke;
	const gfxTexture *lastTarget = gfxPipeline::GetRenderTarget();
	const gfxTexture *lastDepth = gfxPipeline::GetDepthTarget();

	Matrix44 camera;
	camera.Identity();
	camera.d.y = vehicle.ViewerHeight;
	camera.d.z = vehicle.ViewerDistance;
	float lookAt = vehicle.LookAtHeight;
	camera.c.Set(camera.d);
	camera.c.y -= lookAt;
	camera.c.Normalize3();
	camera.a.Set(camera.c.z, 0.0f, -camera.c.x, 0.0f);
	camera.a.Normalize3();
	camera.b.Cross3(camera.c, camera.a);

	Matrix44 offset;
	offset.MakeTranslate(type.OffsetX, type.OffsetY, 0.0f);
	offset.Dot(camera);
	memcpy(&camera, &offset, sizeof(camera));

	Matrix44 world;
	if (current) {
		Angle = TurnBy(Angle) + datTimeManager::GetSeconds() * DefaultSpin;
		world.MakeRotY(Angle);
	} else {
		LastAngle = TurnBy(LastAngle) + datTimeManager::GetSeconds() * DefaultSpin;
		world.MakeRotY(LastAngle);
	}

	gfxLight lights[LightCount];
	for (int i = 0; i < LightCount; i++) {
		lights[i].Type = gfxLight::Directional;
		lights[i].Diffuse.Set(type.Lights[i].DiffuseColor);
		lights[i].Ambient.Set(0.0f, 0.0f, 0.0f, 0.0f);
		lights[i].Specular.Set(0.0f, 0.0f, 0.0f, 0.0f);
		lights[i].Direction.Set(type.Lights[i].Direction);
		lights[i].Direction.Normalize();
		lights[i].Range = 0.0f;
		lights[i].Attenuation0 = 1.0f;
		lights[i].Attenuation1 = 0.0f;
		lights[i].Attenuation2 = 0.0f;
		lights[i].Theta = 0.0f;
		lights[i].Phi = 0.0f;
		gfxRenderState::SetLight(i, &lights[i]);
		gfxRenderState::LightEnable(i, true);
	}
	gfxRenderState::SetAmbient(PackColor(type.AmbientLight));

	mcUiVehicleModels *models = mcUiAsyncIo::Instance->GetVehicle(vehicle.Picture, current ? Color : LastColor);
	if (ColorTarget && models) {
		float aspect = (float)ColorTarget->Height / ColorTarget->Width;
		float height = type.Width * aspect;
		int top = (type.Width - height) * 0.5f;

		gfxTexture *smokeTexture = 0;
		if (uiBase::Get()->Find(SmokeName, smoke, "mcUiSmoke"))
			smokeTexture = static_cast<mcUiSmoke &>(*smoke).Render(type.SmokeColor);

		gfxRenderState::SetColorWrite(true, true);
		gfxPipeline::SetViewport(Viewport);
		gfxRenderState::SetZWriteEnable(true);
		gfxRenderState::SetZTestEnable(true);
		gfxPipeline::SetRenderTarget(ColorTarget, DepthTarget, 0);
		gfxPipeline::Clear(gfxPipeline::CLEAR_ALL, 0, 1.0f, 0);
		Viewport->Perspective(type.FovY * aspect, 0.0f, type.NearClip, type.FarClip);
		gfxRenderState::SetColorWrite(true, true);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetLighting(true);
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetCamera(camera);
		gfxRenderState::SetWorld(world);

		gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 0x80);
		gfxRenderState::SetAlphaBlend(true);
		CubeMap->Begin();
		for (int side = 0; side < 6; side++) {
			CubeMap->BeginSide(camera, side);
			gfxPipeline::Clear(7, PackColor(0.0f, 0.0f, 0.0f, 1.0f), 1.0f, 0);
			gfxRenderState::SetTexture(ReflectionMap);
			gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
			gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
			int left = gfxPipeline::m_Viewport->CurrentWindow.X;
			int right = left + gfxPipeline::m_Viewport->CurrentWindow.Width;
			int up = gfxPipeline::m_Viewport->CurrentWindow.Y;
			int down = up + gfxPipeline::m_Viewport->CurrentWindow.Height;
			unsigned char gray = type.mEnvironmentMapIntensity * 255.0f;
			gfxDrawRect(left, up, right, down, 0, ReflectionMap->Height, ReflectionMap->Width, 0, PackColor(gray, gray, gray, 255), 1, 0, 0.0f);
			gray = type.mEnvironmentMapIntensity * 255.0f;
			gfxDrawRect(left, up, right, down, 0, 0, ReflectionMap->Width, ReflectionMap->Height, PackColor(gray, gray, gray, 255), 1, 0, 0.0f);
			if (smokeTexture) {
				gfxRenderState::SetTexture(smokeTexture);
				gfxDrawRect(left, up, right, down, 0, smokeTexture->Height, smokeTexture->Width, 0, PackColor(type.SmokeColor), 1, 0, 0.0f);
			}
		}
		CubeMap->End();
		gfxRenderState::SetBlendSet(blendSet, 0x80);

		gfxCubeMap::BeginReflection(true);
		CubeMap->SetTexture(1);
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetAlphaRef(0xff);
		gfxRenderState::SetAlphaCompare((gfxCompare)7);
		DrawModels(models);
		gfxRenderState::SetAlphaCompare((gfxCompare)2);
		DrawModels(models);
		gfxCubeMap::EndReflection();
		gfxPipeline::Clear(gfxPipeline::CLEAR_Z, 0, 1.0f, 0);
		gfxRenderState::SetColorWrite(false, true);
		gfxRenderState::SetAlphaCompare((gfxCompare)7);
		DrawModels(models);
		gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);

		gfxRenderState::SetCull(lastCull);
		gfxPipeline::SetRenderTarget(lastTarget, lastDepth, 0);
		gfxPipeline::SetViewport(lastViewport);
		gfxRenderState::SetTexTransform(0, 0, false, 0, 0);
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetZTestEnable(false);
		gfxRenderState::SetLighting(false);
		gfxRenderState::SetAlphaRef(0);
		gfxRenderState::SetAlphaCompare(gfxCompareAlways);
		gfxRenderState::SetColorWrite(true, true);
		gfxRenderState::SetTexture(ColorTarget);
		gfxDrawRect(type.PosX, type.PosY + top, type.PosX + type.Width, (int)height + type.PosY + top, 0, 0, ColorTarget->Width,
			ColorTarget->Height, PackColor(255, 255, 255, (unsigned char)(alpha * 255.0f)), 1, 0, 0.0f);
	}

	gfxRenderState::SetBlendSet(lastBlendSet, 0x80);
	gfxRenderState::SetZWriteEnable(lastZWrite);
	gfxRenderState::SetZTestEnable(lastZTest);
	gfxRenderState::SetLighting(lastLighting);
	gfxRenderState::LightEnable(1, lastLight);
	gfxRenderState::SetCamera(lastCamera);
	gfxRenderState::SetColor(0xffffffff);
	gfxRenderState::SetAlphaRef(0);
	gfxRenderState::SetAlphaCompare(gfxCompareNotEqual);
}
