// The names are ours.
#include "mcgame/carmodel.h"
#include "core/new.h"
#include "core/output.h"
#include "data/callback.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/replay.h"
#include "data/timemgr.h"
#include "gfx/cubemap.h"
#include "gfx/dx9pipe.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "gfx/color.h"
#include "gfx/pipeline.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mceffects/carreflection.h"
#include "mceffects/exhaust.h"
#include "mceffects/mceffects.h"
#include "mceffects/mcshadow.h"
#include "mceffects/mcspotlight.h"
#include "mcgame/cardamage.h"
#include "mcgame/carsim.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mclevel/envmap.h"
#include "mclevel/level.h"
#include "model/getpivot.h"
#include "ph/collider.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "ph/material.h"
#include "snd_control/control3d.h"
#include "swptx/birth.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "vector/mathutil.h"
#include "vehicle/splash.h"
#include "vehicle/wheel.h"

enum { ICON_OPPONENT, ICON_FLAG, ICON_BOMB, NumIcons };

mcShadowModel *IconShadows[NumIcons];             // 0x0069934C
gfxModel *IconModels[NumIcons];                   // 0x00699358
gfxTexture *RainTexture;                          // 0x00699364
gfxTexture *MistTexture;                          // 0x00699368
gfxTexture *ShallowWaterTexture;                  // 0x0069936C
gfxTexture *DeepWaterTexture;                     // 0x00699370
gfxTexture *EngineSmokeTexture;                   // 0x00699374
gfxTexture *ExplosionSmokeTexture;                // 0x00699378
gfxTexture *MissileSmokeTexture;                  // 0x0069937C
gfxTexture *BulletSmokeTexture;                   // 0x00699380
gfxTexture *BulletFlashTexture;                   // 0x00699384
gfxTexture *NoiseTexture;                         // 0x00699388
gfxTexture *EngineFireTexture;                    // 0x0069938C
gfxTexture *ExplosionFireTexture;                 // 0x00699390
gfxTexture *MissileFireTexture;                   // 0x00699394
gfxTexture *EngineSparksTexture;                  // 0x00699398
bool Unknown006629EC = true;                      // 0x006629EC, the icons are drawn. Replays clear it.
bool Unknown0069939C;
bool SavedAlphaBlend = gfxRenderState::GetAlphaBlend();	// 0x0069939E
bool SavedZWriteEnable = gfxRenderState::GetZWriteEnable();	// 0x0069939D
gfxBlendSet SavedBlendSet = gfxRenderState::GetBlendSet();	// 0x006993A8

// 0x004C4260
void LoadCarModelIcons()
{
	IconModels[ICON_OPPONENT] = gfxGetModel("model", "hud_opponent_icon", 0, 0x112);
#line 333 "carmodel.c"
	IconShadows[ICON_OPPONENT] = NEW mcShadowModel;
	IconShadows[ICON_OPPONENT]->Load("hud_opponent_icon", false);
	IconModels[ICON_FLAG] = gfxGetModel("model", "checkpoint_flag", 0, 0x112);
#line 341 "carmodel.c"
	IconShadows[ICON_FLAG] = NEW mcShadowModel;
	IconShadows[ICON_FLAG]->Load("checkpoint_flag_em", false);
	IconModels[ICON_BOMB] = gfxGetModel("model", "bomb_icon", 0, 0x112);
#line 349 "carmodel.c"
	IconShadows[ICON_BOMB] = NEW mcShadowModel;
	IconShadows[ICON_BOMB]->Load("bomb_icon_em", false);

	RainTexture = gfxGetTexture("fx_splash", true, false);
	MistTexture = gfxGetTexture("fx_smoke_particle", true, false);
	ShallowWaterTexture = gfxGetTexture("fx_splash", true, false);
	DeepWaterTexture = gfxGetTexture("fx_splash", true, false);
	EngineFireTexture = gfxGetTexture("fx_flame01", true, false);
	EngineSmokeTexture = gfxGetTexture("fx_smoke_particle", true, false);
	EngineSparksTexture = gfxGetTexture("fx_enginespark", true, false);
	ExplosionFireTexture = gfxGetTexture("fx_flame01", true, false);
	ExplosionSmokeTexture = gfxGetTexture("fx_smoke_particle", true, false);
	MissileFireTexture = gfxGetTexture("fx_flame01", true, false);
	MissileSmokeTexture = gfxGetTexture("fx_smoke_particle", true, false);
	BulletSmokeTexture = gfxGetTexture("fx_smoke_particle", true, false);
	BulletFlashTexture = gfxGetTexture("fx_explosion_particle", true, false);
	NoiseTexture = gfxGetTexture("fx_noise", true, false);
}

// 0x004C4470
void mcCarModel::FileIO(datParser &parser)
{
	parser.AddValue("m_lightningStartColor", &m_lightningStartColor);
	parser.AddValue("m_lightningEndColor", &m_lightningEndColor);
	parser.AddValue("m_lightningDetailLevel", &m_lightningDetailLevel);
	parser.AddValue("m_lightningNumberOfForks", &m_lightningNumberOfForks);
	parser.AddValue("m_lightningForkShape", &m_lightningForkShape);
	parser.AddValue("SuspensionLimitFront", &SuspensionLimitFront);
	parser.AddValue("SuspensionLimitRear", &SuspensionLimitRear);
	Icon.FileIO(parser);
}

// 0x004C4540
void mcCarModel::Reset()
{
	LightFlags = 0xF;
	UnknownA161 = false;
	MissileActive = false;
	ShallowWater->Reset();
	Mist->Reset();
	Rain->Reset();
	DeepWater->Reset();
	EngineFire->Reset();
	EngineSmoke->Reset();
	ExplosionFire->Reset();
	ExplosionSmoke->Reset();
	EngineSparks->Reset();
	if (HasWeapons) {
		MissileFire->Reset();
		MissileSmoke->Reset();
		BulletSmoke->Reset();
		BulletFlash->Reset();
	}
	MissileHit = false;
}

// 0x004C4A30
void mcCarModel::FireMissile(bool back)
{
	if (!MissileActive && HasWeapons) {
		MissileTime = 3.0f;
		MissileVelocity = -Matrix->c * (CarSim->Speed + 40.0f);
		MissileMatrix = *Matrix;
		MissileMatrix.d.y += 1.0f;
		if (back)
			MissileMatrix.FUN_00607050(3.1415927f);
		MissilePitch = MissileMatrix.c.y;
		Vector3 offset = Matrix->c * 2.0f;
		MissileMatrix.d.Subtract(offset);
		MissileActive = true;
		MissileSound->Stop();
		MissileSound->SetPosition(Matrix->d);
		MissileSound->Play();
	}
}

// 0x004C4B90
void mcCarModel::ResetDamage()
{
	GetType()->Reset();
}

// 0x004C4BC0
void mcCarModel::SetLights(int lights, bool on)
{
	if (on)
		LightFlags |= lights;
	else
		LightFlags &= ~lights;
}

// 0x004C4BF0
void mcCarModel::SetHeadlights(bool on)
{
	if (on != Headlights[0]->HighBeam && on)
		UnknownA164 = !UnknownA164;
	Headlights[0]->HighBeam = on;
	Headlights[1]->HighBeam = on;
}

// 0x004C4C30
void mcCarModel::UpdateLod()
{
	if (datReplay::IsPlaying()) {
		CarLod = 0;
		return;
	}
	float distance = GetPosition().Dist((const Vector3 &)gfxRenderState::GetCamera().d) - GetRadius();
	if (distance <= CarSim->MediumLod)
		CarLod = 0;
	else if (distance < CarSim->LowLod)
		CarLod = 1;
	else if (distance < CarSim->VeryLowLod)
		CarLod = 2;
	else
		CarLod = 3;
}

// 0x004C4CF0
void mcCarModel::DrawIconText(int color, const Vector3 &position, const wchar_t *text)
{
	txtFormat format;
	format.SetAlign(txtFormat::CENTER);
	format.Left = 0;
	format.Right = 0;
	Matrix34 matrix;
	matrix.Identity3x3();
	matrix.d = position;
	gfxRenderState::SetWorld(matrix);
	Vector4 top(0.0f, 2.2f, 0.0f, 1.0f);
	Vector4 screen;
	gfxPipeline::m_Viewport->Project(screen, top);
	if (screen.w <= 0.0f || screen.w >= 1.0f || screen.x <= 0.0f || gfxPipeline::m_iWidth <= screen.x || screen.y <= 0.0f ||
		gfxPipeline::m_iHeight <= screen.y || screen.z >= 1.0f || screen.z <= 0.0f)
		return;
	float size = screen.w * 8.0f;
	float scale = size * 2.5f;
	scale *= gfxPipeline::m_iWidth / 640;
	float alpha = 1.0f;
	if (scale < 0.35f)
		alpha = 1.0f - (0.35f - scale) * 5.0f;
	if (scale > 4.0f)
		scale = 4.0f;
	else if (scale < 0.5f)
		scale = 0.5f;
	if (screen.w >= 0.1f)
		alpha *= Clamp((0.24f - screen.w) * (1.0f / (0.24f - 0.1f)), 0.0f, 1.0f);
	if (alpha < 0.4f)
		return;
	const Vector4 &icon = ICONGLOBAL->m_iconColor[color];
	format.Color = (((unsigned char)(alpha * 255.0f) << 8 | (unsigned char)(icon.x * 255.0f)) << 8 | (unsigned char)(icon.y * 255.0f)) << 8 |
		(unsigned char)(icon.z * 255.0f);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	gfxRenderState::SetColorWrite(true, true);
	Font->Draw(screen.x, screen.y, text, scale, scale, &format, false, 0);
}

// Draws the name of the driver above the car, and an icon with the laser beams that make it.
// 0x004C5030
void mcCarModel::FUN_004c5030(int color, int icon, const wchar_t *name, bool flash, bool immune, bool always)
{
	if (!Matrix || !(always || Unknown006629EC) || !Unknown965C)
		return;
	const Vector4 &startColor = ICONGLOBAL->m_laserStartColor[color];
	const Vector4 &endColor = ICONGLOBAL->m_laserEndColor[color];
	const Vector4 &iconColor = ICONGLOBAL->m_iconColor[color];
	gfxRenderState::SetTexture(NoiseTexture);
	Matrix34 start;
	start.Identity();
	start.d.Set(Matrix->d);
	start.d.y += 1.0f;
	Matrix34 matrix;
	matrix = start;
	matrix.d.y += Icon.m_iconHeight;
	matrix.Rotate(matrix.b, datTimeManager::GetElapsedTime() * -1.0f);
	matrix.Scale(Icon.m_iconScale);
	mcShadowModel *shadow = IconShadows[icon];
	shadow->SetMatrix(matrix);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetFog(false);
	if (!shadow->NumOutlineEdges)
		shadow->FindOutline(start.d);
	if (!shadow->NumOutlineEdges)
		return;
	if (icon == ICON_OPPONENT) {
		vglBegin(gfxLines, shadow->NumOutlineEdges * 2);
		int i;
		for (i = 0; i < shadow->NumEdges; i++) {
			if (shadow->Edges[i].IsOutline) {
				float t = (float)i / shadow->NumEdges;
				Vector3 a, b;
				a = shadow->Vertices[shadow->Edges[i].Vertices[0]];
				b = shadow->Vertices[shadow->Edges[i].Vertices[1]];
				a.Dot(shadow->Matrix);
				b.Dot(shadow->Matrix);
				Vector3 end;
				end.Lerp(LocalRandom.frand(), a, b);
				vglColor(startColor);
				vglTexCoord2f(0.0f, t);
				vgl_VERTEX_VCT1(start.d.x, start.d.y + Icon.m_iconStartHeight, start.d.z);
				vglColor(endColor);
				vglTexCoord2f(1.0f, t);
				vgl_VERTEX_VCT1(end);
			}
		}
		vglEnd();
		float s = fmodf(0.0f, 1.0f);
		vglBegin(gfxTriangles, shadow->NumOutlineEdges * 3);
		for (i = 0; i < shadow->NumEdges; i++) {
			if (shadow->Edges[i].IsOutline) {
				Vector3 a, b;
				a = shadow->Vertices[shadow->Edges[i].Vertices[0]];
				b = shadow->Vertices[shadow->Edges[i].Vertices[1]];
				float alpha = LocalRandom.frand() * 0.25f + 0.25f;
				a.Dot(shadow->Matrix);
				b.Dot(shadow->Matrix);
				vglTexCoord2f(s, 0.0f);
				vglColor4f(startColor.x, startColor.y, startColor.z, alpha);
				vgl_VERTEX_VCT1(start.d.x, start.d.y + Icon.m_iconStartHeight, start.d.z);
				vglTexCoord2f(s, 1.0f);
				vglColor4f(endColor.x, endColor.y, endColor.z, alpha);
				vgl_VERTEX_VCT1(a);
				vglTexCoord2f(s + 1.0f, 1.0f);
				vgl_VERTEX_VCT1(b);
			}
		}
		vglEnd();
	}
	gfxRenderState::SetColor(PackColor(iconColor.x, iconColor.y, iconColor.z));
	Matrix44 texMatrix;
	texMatrix.Identity();
	texMatrix.d.Set(fmodf(datTimeManager::GetElapsedTime() * 0.2f, 1.0f), 0.0f, 0.0f, 0.0f);
	texMatrix.a.Scale(0.25f);
	texMatrix.b.Scale(0.25f);
	texMatrix.d.Scale(0.25f);
	gfxRenderState::SetTexTransform(0, 2, false, 0, 0);
	gfxRenderState::SetTexMatrix(0, texMatrix);
	gfxRenderState::SetBlendSet(gfxBlendAddAll, 128);
	gfxRenderState::SetWorld(shadow->Matrix);
	Vector3 camera((const Vector3 &)gfxRenderState::GetCamera().d);
	Vector4 flashColor(ICONGLOBAL->m_flagFlashColor);
	float t;
	if (!flash)
		t = 0.0f;
	else
		t = (sinf(datTimeManager::GetElapsedTime() * ICONGLOBAL->m_flagFlashRate * 2.0f) + 1.0f) * 0.5f;
	if (immune)
		t = 0.0f;
	Vector4 current;
	current.Lerp(t, iconColor, flashColor);
	if (immune)
		current.Scale((sinf(datTimeManager::GetElapsedTime() * ICONGLOBAL->m_flagImmuneFlashRate) + 1.0f) * 0.5f);
	float alpha = 1.0f - Clamp(camera.Dist(shadow->Matrix.d) * (1.0f / 150.0f), 0.01f, 0.99f);
	gfxRenderState::SetColor(PackColor(current.x * alpha, current.y * alpha, current.z * alpha, alpha));
	IconModels[icon]->Draw(IconModels[icon]->Shaders, 1);
	vglColor3f(iconColor.x, iconColor.y, iconColor.z);
	if (icon == ICON_OPPONENT)
		shadow->DrawOutline();
	if (NETMGR->IsActive() && name)
		DrawIconText(color, Matrix->d, name);
	gfxRenderState::SetTexTransform(0, 0, false, 0, 0);
	gfxRenderState::SetColor(0xffffffff);
}

// On a surface of the kind that has this effect, a guess.
inline bool IsInWater(const vehWheel *wheel)
{
	enum { PTX_WATER = 6 };
	return wheel->OnGround && (wheel->Material->PtxIndex[0] == PTX_WATER || wheel->Material->PtxIndex[1] == PTX_WATER);
}

// On a road that the rain can reach: the other kinds of sound are for tunnels.
inline bool IsOnOpenRoad(const vehWheel *wheel)
{
	return wheel->OnGround && (wheel->Material->SndFx == 0 || wheel->Material->SndFx == 3);
}

// The drops and the mist behind the wheels on a wet road.
// 0x004C68E0
void mcCarModel::UpdateRain()
{
	vehCarSim *carSim = CarSim;
	if (!RAIN->Active && !IsInWater(carSim->WheelBackLeft))
		return;
	Rain->Position = Matrix->d;
	Vector3 move = carSim->GetICS()->Velocity * datTimeManager::GetSeconds();
	float distance = carSim->Speed * datTimeManager::GetSeconds();
	float size = Rain->Rule->Keys[0].Radius.x;
	if (size < 0.25f)
		size = 0.25f;
	float mist = distance / size * 0.5f;
	float amount = carSim->Speed * (1.0f / 75.0f);
	if (carSim->Speed < 10.0f) {
		mist = 0.0f;
		amount = 0.0f;
	} else {
		float scale = amount * 0.25f;
		mist *= scale;
	}
	Vector3 backLeft, backRight, frontLeft, frontRight;
	backLeft = carSim->WheelBackLeft->WheelMatrix.d;
	if (carSim->WheelBackRight)
		backRight = carSim->WheelBackRight->WheelMatrix.d;
	else
		backRight = carSim->WheelBackLeft->WheelMatrix.d;
	frontLeft = carSim->WheelFrontLeft->WheelMatrix.d;
	if (carSim->WheelFrontRight)
		frontRight = carSim->WheelFrontRight->WheelMatrix.d;
	else
		frontRight = carSim->WheelFrontLeft->WheelMatrix.d;
	Mist->Rule->Velocity = carSim->GetICS()->Velocity * 0.5f;
	Vector3 rightVelocity, leftVelocity;
	rightVelocity = carSim->GetICS()->Velocity * Unknown96C8;
	rightVelocity += Matrix->a * Unknown96C4;
	leftVelocity = carSim->GetICS()->Velocity * Unknown96C8;
	leftVelocity.Subtract(Matrix->a * Unknown96C4);

	amount *= 0.75f;
	static float rainSpew;                               // 0x006993BC
	int count = (int)amount;
	rainSpew += amount - count;
	if (rainSpew > 1.0f) {
		int more = (int)rainSpew;
		count += more;
		rainSpew -= more;
	}
	if (count > 10)
		count = 10;
	count /= CurrentRace.NumViews;
	int i;
	for (i = 0; i < count; i++) {
		float t = i / amount;
		Rain->Rule->Velocity = leftVelocity;
		if (IsOnOpenRoad(carSim->WheelBackLeft)) {
			Rain->Position = backLeft + move * t;
			Rain->Birth(1);
		}
		if (IsOnOpenRoad(carSim->WheelFrontLeft)) {
			Rain->Position = frontLeft + move * t;
			Rain->Birth(1);
		}
		Rain->Rule->Velocity = rightVelocity;
		if (carSim->WheelBackRight) {
			if (IsOnOpenRoad(carSim->WheelBackRight)) {
				Rain->Position = backRight + move * t;
				Rain->Birth(1);
			}
		} else if (IsOnOpenRoad(carSim->WheelBackLeft)) {
			Rain->Position = backRight + move * t;
			Rain->Birth(1);
		}
		if (carSim->WheelFrontRight) {
			if (IsOnOpenRoad(carSim->WheelFrontRight)) {
				Rain->Position = frontRight + move * t;
				Rain->Birth(1);
			}
		} else if (IsOnOpenRoad(carSim->WheelFrontLeft)) {
			Rain->Position = frontRight + move * t;
			Rain->Birth(1);
		}
	}

	mist *= 0.75f;
	static float mistSpew;                               // 0x006993B8
	count = (int)mist;
	mistSpew += mist - count;
	if (mistSpew > 1.0f) {
		int more = (int)mistSpew;
		count += more;
		mistSpew -= more;
	}
	if (count > 10)
		count = 10;
	count /= CurrentRace.NumViews;
	static bool odd;                                     // 0x006993B4, nothing reads it
	for (i = 0; i < count; i++) {
		float t = i / amount;
		if (IsOnOpenRoad(carSim->WheelFrontLeft)) {
			Mist->Position = frontLeft + move * t;
			Mist->Birth(1);
		}
		if (carSim->WheelFrontRight) {
			if (IsOnOpenRoad(carSim->WheelFrontRight)) {
				Mist->Position = frontRight + move * t;
				Mist->Birth(1);
			}
		} else if (IsOnOpenRoad(carSim->WheelFrontLeft)) {
			Mist->Position = frontRight + move * t;
			Mist->Birth(1);
		}
		odd = !odd;
	}
}

// 0x004C9010
void mcCarModel::BeginReflection(bool envMap)
{
	SavedAlphaBlend = gfxRenderState::GetAlphaBlend();
	SavedZWriteEnable = gfxRenderState::GetZWriteEnable();
	SavedBlendSet = gfxRenderState::GetBlendSet();
	if (UnknownA161) {
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetLighting(false);
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		gfxRenderState::SetZWriteEnable(false);
		gfxSetPixelShader(0);
		gfxSetRenderState(D3DRS_TEXTUREFACTOR, 0x4B4B4B4B);
		gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_MODULATE);
		gfxSetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		gfxSetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_TFACTOR);
		gfxSetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
		gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACENORMAL);
		gfxSetSamplerState(1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		gfxSetSamplerState(1, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
		gfxSetSamplerState(1, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		gfxSetSamplerState(1, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		gfxSetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
		gfxSetTextureStageState(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		Matrix44 matrix;
		matrix.Identity();
		matrix.a.x = 0.5f;
		matrix.b.y = 0.5f;
		matrix.c.x = 0.5f;
		matrix.c.y = 0.5f;
		gfxRenderState::SetTexMatrix(1, matrix);
		lpD3DDevice->SetTexture(2, 0);
		lpD3DDevice->SetTexture(3, 0);
		gfxDisableNextStage = false;
	} else {
		gfxRenderState::SetZWriteEnable(true);
		mcCarReflection::Begin(mcCarReflection::MODE_CAR);
		gfxCubeMap::BeginReflection(true);
	}
	if (envMap && LEVEL->EnvMap)
		LEVEL->EnvMap->SetTexture(1, UnknownA161);
}

// 0x004C92F0
void mcCarModel::EndReflection()
{
	if (!UnknownA161) {
		gfxCubeMap::EndReflection();
		mcCarReflection::End();
	} else {
		lpD3DDevice->SetTexture(1, 0);
		gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		gfxRenderState::SetTexMatrix(1, M44_IDENTITY);
	}
	gfxRenderState::SetAlphaBlend(SavedAlphaBlend);
	gfxRenderState::SetBlendSet(SavedBlendSet, 128);
	gfxRenderState::SetZWriteEnable(SavedZWriteEnable);
}

// 0x004C93A0
void mcCarModel::DrawPanels(const Matrix34 *matrices, int lod)
{
	BeginReflection(true);
	for (int i = 0; i < mcCarModelType::MaxPanels; i++) {
		gfxModel *model = GetType()->GetPanelModel(i, lod);
		if (model) {
			gfxRenderState::SetWorld(matrices[i]);
			model->Draw(model->Shaders, 0);
		}
	}
	EndReflection();
}

// 0x004C9400
void mcCarModel::UpdatePanels()
{
	for (int i = 0; i < mcCarModelType::MaxPanels; i++)
		GetType()->UpdatePanel(i, *Matrix, CarSim->Collider->InertialCS->Velocity);
}

// 0x004C9430
float mcCarModel::UpdateTrunk()
{
	LastMatrix.a.Set(Matrix->a);
	LastMatrix.b.Set(Matrix->b);
	LastMatrix.c.Set(Matrix->c);
	LastMatrix.d.x = Matrix->d.x;
	LastMatrix.d.z = Matrix->d.z;
	float move = Matrix->d.y - LastMatrix.d.y;
	LastMatrix.d.y = Matrix->d.y;
	if (move > 2.0f)
		move = 2.0f;
	if (TrunkAngle == 0.0f && move < 0.0f) {
		move = fabsf(move);
		if (move > 0.005f)
			TrunkSpeed = move * 10.0f + 1.75f;
	}
	TrunkSpeed -= 0.35f;
	if (TrunkSpeed < -3.0f)
		TrunkSpeed = -3.0f;
	if (TrunkAngle > 20.0f)
		TrunkAngle += TrunkSpeed;
	TrunkAngle += TrunkSpeed;
	if (TrunkAngle > 40.0f) {
		TrunkAngle = 40.0f;
		if (TrunkSpeed > 0.0f)
			TrunkSpeed = 0.0f;
	}
	if (TrunkAngle < 0.0f) {
		if (TrunkSound && GetType()->PanelStates[mcCarModelType::PANEL_TRUNK] >= mcCarModelType::PANEL_DAMAGED && TrunkAngle != TrunkSpeed)
			TrunkSound->Play();
		TrunkAngle = 0.0f;
	}
	if (TrunkSound)
		TrunkSound->SetPosition(Matrix->d);
	return TrunkAngle;
}

// 0x004C9600
mcCarModel::~mcCarModel()
{
	delete Exhaust;
	delete Headlights[0];
	delete Headlights[1];
	delete Shadow;
	delete MissileSound;
	delete TrunkSound;
	Hide();
	if (Type)
		Type->Release();
	Rain->Rule->Release();
	Mist->Rule->Release();
	ShallowWater->Rule->Release();
	DeepWater->Rule->Release();
	EngineFire->Rule->Release();
	EngineSmoke->Rule->Release();
	ExplosionFire->Rule->Release();
	ExplosionSmoke->Rule->Release();
	EngineSparks->Rule->Release();
	if (HasWeapons) {
		MissileFire->Rule->Release();
		MissileSmoke->Rule->Release();
		BulletSmoke->Rule->Release();
		BulletFlash->Rule->Release();
	}
	SWPTX->Remove(Rain);
	SWPTX->Remove(Mist);
	SWPTX->Remove(ShallowWater);
	SWPTX->Remove(DeepWater);
	SWPTX->Remove(EngineFire);
	SWPTX->Remove(EngineSmoke);
	SWPTX->Remove(ExplosionFire);
	SWPTX->Remove(ExplosionSmoke);
	SWPTX->Remove(EngineSparks);
	if (HasWeapons) {
		SWPTX->Remove(MissileFire);
		SWPTX->Remove(MissileSmoke);
		SWPTX->Remove(BulletSmoke);
		SWPTX->Remove(BulletFlash);
	}
	delete RainCallback;
	txtFreeFontTex(Font);
	mcCarModelManager::Free();
}

// 0x004C9930
void FreeCarModelIcons()
{
	for (int i = 0; i < NumIcons; i++) {
		gfxReleaseModel(IconModels[i]);
		IconModels[i] = 0;
		delete IconShadows[i];
		IconShadows[i] = 0;
	}
	gfxReleaseTexture(RainTexture);
	gfxReleaseTexture(MistTexture);
	gfxReleaseTexture(ShallowWaterTexture);
	gfxReleaseTexture(DeepWaterTexture);
	gfxReleaseTexture(EngineFireTexture);
	gfxReleaseTexture(EngineSmokeTexture);
	gfxReleaseTexture(EngineSparksTexture);
	gfxReleaseTexture(ExplosionFireTexture);
	gfxReleaseTexture(ExplosionSmokeTexture);
	gfxReleaseTexture(MissileFireTexture);
	gfxReleaseTexture(MissileSmokeTexture);
	gfxReleaseTexture(BulletSmokeTexture);
	gfxReleaseTexture(BulletFlashTexture);
	gfxReleaseTexture(NoiseTexture);
}

// The car upside down below the water.
// 0x004CAA70
void mcCarModel::DrawWaterReflection()
{
	UnknownA163 = false;
	Matrix34 matrix;
	matrix.Set(*Matrix);
	matrix.b.Scale(-1.0f);
	float height = 1000.0f;
	int count = CarSim->WheelCount;
	for (int i = 0; i < count; i++) {
		if (!CarSim->Wheels[i].OnGround)
			return;
		height = Min(CarSim->Wheels[i].WheelMatrix.d.y - CarSim->Wheels[i].Radius, height);
	}
	if (gfxRenderState::GetCamera().d.y < height)
		return;
	float above = Matrix->d.y - height;
	matrix.d = Matrix->d;
	matrix.d.y = height - above - 0.2f;
	gfxRenderState::SetWorld(M34_IDENTITY);
	LEVEL->GetLight(Matrix->d, 1.0f, 5);
	BeginReflection(true);
	gfxModel *model = GetType()->Bodies[2];
	if (model) {
		gfxRenderState::SetWorld(matrix);
		model->Draw(model->Shaders, 0);
	}
	EndReflection();
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	gfxRenderState::SetZWriteEnable(true);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::DisableAllLights();
	gfxRenderState::SetWorld(M34_IDENTITY);
}

// 0x004CDCB0
void mcCarModel::Init(const char *name, const Matrix34 &matrix, vehCarSim *carSim, bool damage, bool highLods, bool bike)
{
	SetName(name);
	Unlink();
	Type = mcCarModelManager::GetInstance()->Create("model", name, damage, highLods, bike);
	Matrix = &matrix;
	CarSim = carSim;
	int count = GetType()->NumPaints;
	if (count)
		Paint = Random.irand(count - 1) + 1;
	if (SWPTX) {
		Rain = SWPTX->Add("tune/vehicle/rainParticle", 128);
		Rain->Rule->SetTexture(RainTexture, 1, 1);
		Mist = SWPTX->Add("tune/vehicle/mistParticle", 256);
		Mist->Rule->SetTexture(MistTexture, 1, 1);
		ShallowWater = SWPTX->Add("tune/vehicle/shallowWaterParticle", 256);
		ShallowWater->Rule->SetTexture(ShallowWaterTexture, 1, 1);
		DeepWater = SWPTX->Add("tune/vehicle/deepWaterParticle", 128);
		DeepWater->Rule->SetTexture(DeepWaterTexture, 1, 1);
		EngineFire = SWPTX->Add("tune/vehicle/engineFire", 32);
		EngineFire->Rule->SetTexture(EngineFireTexture, 1, 1);
		EngineSmoke = SWPTX->Add("tune/vehicle/engineSmoke", 96);
		EngineSmoke->Rule->SetTexture(EngineSmokeTexture, 1, 1);
		EngineSparks = SWPTX->Add("tune/vehicle/engineSparks", 32);
		EngineSparks->Rule->SetTexture(EngineSparksTexture, 1, 1);
		ExplosionFire = SWPTX->Add("tune/vehicle/explosionFire", 32);
		ExplosionFire->Rule->SetTexture(ExplosionFireTexture, 1, 1);
		ExplosionSmoke = SWPTX->Add("tune/vehicle/explosionSmoke", 96);
		ExplosionSmoke->Rule->SetTexture(ExplosionSmokeTexture, 1, 1);
		if (HasWeapons) {
			MissileFire = SWPTX->Add("tune/vehicle/missileFire", 32);
			MissileFire->Rule->SetTexture(MissileFireTexture, 1, 1);
			MissileSmoke = SWPTX->Add("tune/vehicle/missileSmoke", 96);
			MissileSmoke->Rule->SetTexture(MissileSmokeTexture, 1, 1);
			BulletSmoke = SWPTX->Add("tune/vehicle/bulletSmoke", 32);
			BulletSmoke->Rule->SetTexture(BulletSmokeTexture, 1, 1);
			BulletFlash = SWPTX->Add("tune/vehicle/bulletFlash", 16);
			BulletFlash->Rule->SetTexture(BulletFlashTexture, 1, 1);
		}
		ComputeRainRadius();
	}
	UnknownA194 = false;
	if (HasWeapons) {
#line 4467 "carmodel.c"
		MissileSound = NEW snd3DControl("HUD:cheat_missle");
		MissileSound->SetGroup(AUDIOMGR->PlayerCarGroup);
	} else {
		MissileSound = 0;
	}
	if (damage) {
#line 4477 "carmodel.c"
		TrunkSound = NEW snd3DControl("trunk_slam:trunk_slam");
		TrunkSound->SetGroup(AUDIOMGR->PlayerCarGroup);
	} else {
		TrunkSound = 0;
	}
	Matrix34 pivot;
	if (PivotExists(name, "hlight0")) {
		char buffer[64];
		formatf(buffer, sizeof(buffer), "%s_hlight0_h", name);
		GetPivot(pivot, name, "hlight0");
		Headlights[0]->SetOffset(pivot);
		Headlights[0]->Model = gfxGetModel("model", "vp_shared_headlight", 0, 0x112);
	}
	if (PivotExists(name, "hlight1")) {
		char buffer[64];
		formatf(buffer, sizeof(buffer), "%s_hlight1_h", name);
		GetPivot(pivot, name, "hlight1");
		Headlights[1]->SetOffset(pivot);
		Headlights[1]->Model = gfxGetModel("model", "vp_shared_headlight", 0, 0x112);
	}
#line 4511 "carmodel.c"
	Exhaust = NEW mcExhaust;
	if (Exhaust) {
		Exhaust->Init(CarSim, name);
		if (PivotExists(name, "flame0")) {
			Matrix34 flame;
			GetPivot(flame, name, "flame0");
			Exhaust->AddPipe(flame, GetType()->Flames[0]);
		}
		if (PivotExists(name, "flame1")) {
			Matrix34 flame;
			GetPivot(flame, name, "flame1");
			Exhaust->AddPipe(flame, GetType()->Flames[1]);
		}
	}
	for (int i = 0; i < 4; i++)
		CopLights[i].Set(GetType()->CopLights[i]);
	Load();
}

// 0x004CE490
mcCarModel::mcCarModel()
{
	mcCarModelManager::Acquire();
	Driver = 0;
	Exhaust = 0;
#line 134 "carmodel.c"
	Headlights[0] = NEW mcSpotlightBeam;
	Headlights[0]->Init(20.0f, 35.0f, 32, 4, Name);
#line 138 "carmodel.c"
	Headlights[1] = NEW mcSpotlightBeam;
	Headlights[1]->Init(20.0f, 35.0f, 32, 4, Name);
	Unknown20 = false;
#line 144 "carmodel.c"
	Shadow = NEW mcCarShadow;
	Shadow->Init(Vector3(2.5f, 5.0f, 5.0f));
	TrunkAngle = 0.0f;
	TrunkSpeed = 0.0f;
	CarLod = 0;
	RainStretch = 0.6f;
	RainStartTangent = 5.0f;
	RainEndTangent = -5.0f;
	RainStartWidth = 0.0f;
	RainEndWidth = 0.86f;
	UnknownA176 = 1;
	VisibleInOwnView = 1;
	Unknown96E4.Set(1.0f, 1.0f, 1.0f, 0.25f);
	Unknown96F4.Set(1.0f, 1.0f, 1.0f, 0.0f);
#line 165 "carmodel.c"
	RainCallback = NEW datCallback((void (datBase::*)())&mcCarModel::ComputeRainRadius, this);
	UnknownA180 = 2.5f;
	Unknown96C4 = 1.0f;
	Unknown96C8 = 0.8f;
	m_lightningStartColor.Set(0.25f, 0.25f, 0.25f, 0.5f);
	m_lightningEndColor.Set(0.0f, 0.0f, 0.0f, 0.0f);
	m_lightningDetailLevel = 5;
	m_lightningNumberOfForks = 3;
	m_lightningForkShape = false;
	UnknownA162 = true;
	UnknownA163 = true;
	BrakeGlow = 0.0f;
	DrawnTrunkAngle = 0.0f;
	ShallowWater = 0;
	Mist = 0;
	Rain = 0;
	DeepWater = 0;
	EngineFire = 0;
	EngineSmoke = 0;
	ExplosionFire = 0;
	ExplosionSmoke = 0;
	MissileFire = 0;
	MissileSmoke = 0;
	BulletSmoke = 0;
	BulletFlash = 0;
	EngineSparks = 0;
	UnknownA160 = false;
	MissileTime = 5.0f;
	MissileVelocity.Zero();
	MissileMatrix.Identity();
	MissileActive = false;
	HasWeapons = true;
	Unknown96CC.Set(0.0f, 0.0f, 0.0f, 0.0f);
	CopLightTime = 0.0f;
	UnknownA161 = false;
	Matrix = 0;
	LastMatrix.Identity();
	Unknown58.Zero();
	Paint = 0;
	UnknownA164 = false;
	Unknown965C = true;
	Font = txtGetFontTex("popup", false);
	SuspensionLimitFront = 0.0f;
	SuspensionLimitRear = 0.0f;
	MissileHit = false;
}
