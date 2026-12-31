// Rain around the camera of each player, its splashes on the road, and the settings of the water that wheels throw up.
// The file name, mcRain and Update are in the exe, and the settings are named after the strings in FileIO. The other names are ours.
#include "mceffects/mcrain.h"
#include "mceffects/mceffects.h"

#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "fx/billboard.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/mcdata.h"
#include "snd_control/bank.h"
#include "snd_control/control.h"
#include "vector/geometry.h"
#include "vector/matrix34.h"
#include "vector/mathutil.h"

#include <math.h>
#include <string.h>

// Water spray

static gfxTexture *SprayTexture;                         // 0x006B1280

static int SprayMaxParticles = 16;                       // 0x00662DFC
static float SprayLife = 0.33f;                          // 0x00662E00
static float SprayParticleSize = 0.06f;                  // 0x00662E0C
static float SpraySizeRate1 = 5.53f;                     // 0x00662E10
static float SpraySizeRate2 = 0.567f;                    // 0x00662E14
static float SprayStartAlpha = 0.15f;                    // 0x00662E18
static float SprayEndAlpha = 0.05f;                      // 0x00662E1C
static float SprayDropSize = 0.01f;                      // 0x00662E20
static float SprayDropAlpha = 0.15f;                     // 0x00662E24
static float SprayDropRandVel = 2.0f;                    // 0x00662E28
static float SprayEmitMod = 0.1f;                        // 0x00662E2C
static float SprayDropAlphaRate = -0.009f;               // 0x00662E30

// 0x0050C8E0
mcWaterSpray::mcWaterSpray()
{
	Unknown1298 = 0;
}

// 0x005C3560
mcWaterSpray::~mcWaterSpray()
{
}

// 0x0050C910
void LoadWaterSpray()
{
	if (!SprayTexture)
		SprayTexture = gfxGetTexture("fx_water_spraying", true, 0);
}

// 0x0050C930
void FreeWaterSpray()
{
	if (SprayTexture) {
		gfxReleaseTexture(SprayTexture);
		SprayTexture = 0;
	}
}

// 0x0050C950
void AddWaterSprayValues(datParser &parser)
{
	parser.AddValue("m_maxParticles", &SprayMaxParticles);
	parser.AddValue("m_life", &SprayLife);
	parser.AddValue("m_particleSize", &SprayParticleSize);
	parser.AddValue("m_sizeRate1", &SpraySizeRate1);
	parser.AddValue("m_sizeRate2", &SpraySizeRate2);
	parser.AddValue("m_startAlpha", &SprayStartAlpha);
	parser.AddValue("m_endAlpha", &SprayEndAlpha);
	parser.AddValue("m_dropSize", &SprayDropSize);
	parser.AddValue("m_dropRandVel", &SprayDropRandVel);
	parser.AddValue("m_emitMod", &SprayEmitMod);
	parser.AddValue("m_dropAlpha", &SprayDropAlpha);
	parser.AddValue("m_dropAlphaRate", &SprayDropAlphaRate);
}

// Rain

struct RainArea {
	Vector3 Center;
	float Radius;                                    // +0x0C
	float Amount;                                    // +0x10
};

mcRain *RAIN;

int NumRainAreas;                                 // 0x006B127C
RainArea RainAreas[32];                           // 0x006B1288

// 0x0050CA70
mcRain::Drop::Drop()
{
	StartPosition.x = 0.0f;
	StartPosition.y = 0.0f;
	StartPosition.z = 0.0f;
	Unknown24 = 1.0f;
	Unknown28 = true;
	Position.x = 0.0f;
	Position.y = 0.0f;
	Position.z = 0.0f;
	Velocity.x = 0.0f;
	Velocity.y = 0.0f;
	Velocity.z = 0.0f;
}

// 0x0050CAA0
mcRain::~mcRain()
{
	RAIN = 0;
	if (Sound) {
		BANKMGR->Unload("rain");
		delete Sound;
	}
	if (SplashTexture)
		gfxReleaseTexture(SplashTexture);
	if (DropTexture)
		gfxReleaseTexture(DropTexture);
}

// 0x0050CB10
const char *mcRain::GetClassName()
{
	return "mcRain";
}

// 0x0050CB20
void ClearRainAreas()
{
	NumRainAreas = 0;
}

// 0x0050CB30
void AddRainArea(const Vector3 &center, const float &radius, const float &amount)
{
	RainAreas[NumRainAreas].Amount = amount;
	RainAreas[NumRainAreas].Center = center;
	RainAreas[NumRainAreas].Radius = radius;
	NumRainAreas++;
}

// 0x0050CB80
void mcRain::UpdateAmount()
{
	Amount = 1.0f;
	Vector3 position;
	position = (const Vector3 &)gfxRenderState::GetCamera().d;
	for (int i = 0; i < NumRainAreas; i++) {
		Vector3 offset;
		offset.Subtract(RainAreas[i].Center, position);
		if (offset.Mag2() < RainAreas[i].Radius * RainAreas[i].Radius)
			Amount = RainAreas[i].Amount;
	}
}

// 0x0050CC20
void mcRain::DrawSplashes()
{
	if (!DrawsSplashes)
		return;
	if (HasSplashTexture)
		gfxRenderState::SetTexture(SplashTexture);
	int count = 0;
	int batch = 32;
	FUN_0057c200(1);
	fxBeginBillboards(batch);
	int left = NumSplashes;
	for (int i = 0; left > 0; i++) {
		if (count >= batch) {
			batch = left < 32 ? left : 32;
			fxEndBillboards();
			fxBeginBillboards(batch);
			count = 0;
		}
		float size = Splashes[i].Size;
		float height = size * SplashYScale;
		unsigned int color = PackColor(Color.x, Color.y, Color.z, Splashes[i].Alpha);
		FUN_0057bf60(0, 0.0f, Splashes[i].Position.x, Splashes[i].Position.y + height, Splashes[i].Position.z, Splashes[i].Size, height, color);
		count++;
		left--;
	}
	fxEndBillboards();
}

// 0x0050CD60
bool mcRain::IsAboveGround(const Ground &ground, const Vector3 &position, float &height)
{
	Vector3 relative;
	relative.Subtract(position, ground.Triangle1[0]);
	if (ground.Type == Ground::TYPE_TRIANGLE) {
		Vector4 plane;
		plane.ComputePlane(ground.Triangle1[0], ground.Triangle1[1], ground.Triangle1[2]);
		height = plane.x * position.x + plane.y * position.y + plane.z * position.z - plane.w;
		return FUN_0060fc90(relative, ground.Triangle1[0], ground.Triangle1[1], ground.Triangle1[2]);
	} else if (ground.Type == Ground::TYPE_QUAD) {
		Vector4 plane;
		plane.ComputePlane(ground.Triangle1[0], ground.Triangle1[1], ground.Triangle1[2]);
		height = plane.x * position.x + plane.y * position.y + plane.z * position.z - plane.w;
		return FUN_0060fc90(relative, ground.Triangle1[0], ground.Triangle1[1], ground.Triangle1[2])
			|| FUN_0060fc90(relative, ground.Triangle2[0], ground.Triangle2[1], ground.Triangle2[2]);
	}
	return false;
}

// 0x0050D4B0
mcRain::Splash::Splash()
{
	Position.Zero();
	Alpha = 0.0f;
}

// 0x0050D4C0
void mcRain::FileIO(datParser &parser)
{
	parser.AddValue("m_active", &Active);
	parser.AddValue("m_cameraVelocityMax", &CameraVelocityMax);
	parser.AddValue("m_moveForward", &MoveForward);
	parser.AddValue("m_color", &Color);
	parser.AddValue("m_windDir", &WindDir);
	parser.AddValue("m_windStrength", &WindStrength);
	parser.AddValue("m_emitRate", &EmitRate);
	parser.AddValue("m_emitRadius", &EmitRadius);
	parser.AddValue("m_emitSpeed", &EmitSpeed);
	parser.AddValue("m_randVel", &RandVel);
	parser.AddValue("m_length", &Length);
	parser.AddValue("m_emitRand", &EmitRand);
	parser.AddValue("m_gustStrength", &GustStrength);
	parser.AddValue("m_gustRate", &GustRate);
	parser.AddValue("m_gustWidth", &GustWidth);
	parser.AddValue("m_splashRate", &SplashRate);
	parser.AddValue("m_splashStartSize", &SplashStartSize);
	parser.AddValue("m_splashEndSize", &SplashEndSize);
	parser.AddValue("m_splashSizeRate", &SplashSizeRate);
	parser.AddValue("m_splashAlphaRate", &SplashAlphaRate);
	parser.AddValue("m_splashStartAlpha", &SplashStartAlpha);
	parser.AddValue("m_splashYScale", &SplashYScale);
	AddWaterSprayValues(parser);
}

// 0x0050D700
mcRain::mcRain()
{
	RAIN = this;
	Color.Set(0.75f, 0.75f, 0.75f, 0.16f);
	Wind.Set(14.0f, 0.0f, 0.0f);
	NextDrop = 0;
	EmitRate = 71.0f;
	EmitSpeed = 50.0f;
	EmitRadius = 10.0f;
	RandVel.Set(10.0f);
	Sound = 0;
	SoundVolume = 0.0f;
	Active = false;
	Length = 0.7f;
	Unknown5981 = true;
	EmitRand.Zero();
	Unknown5904 = 0;
	GustStrength = 20.0f;
	GustRate = 25;
	GustWidth = 4.0f;
	SplashRate = 15.0f;
	SplashStartSize = 0.0f;
	SplashEndSize = 1.07f;
	SplashSizeRate = 0.23f;
	SplashAlphaRate = -0.2f;
	NextSplash = 0;
	SplashStartAlpha = 0.155f;
	WindDir = 0.0f;
	WindStrength = 14.0f;
	CurrentWindStrength = 14.0f;
	WindChangeRate = 0.07f;
	Unknown596C = 90.0f;
	Amount = 1.0f;
	Speed = 0.0f;
	CameraVelocityMax = 100.0f;
	MoveForward = 15.0f;
	Covered = false;
	HasSplashTexture = true;
	DrawsSplashes = true;
	SplashYScale = 0.5f;
	Player = 0;
	SplashTexture = gfxGetTexture("fx_splash", true, 0);
	DropTexture = gfxGetTexture("fx_stealth", true, 0);
	Unknown5910 = false;
	Unknown5914 = 0;

	int size = (int)sqrt((double)NumDrops);
	for (int i = 0; i < size; i++) {
		float x = ((float)i / size - 0.5f) * 2.0f;
		for (int j = 0; j < size; j++) {
			float z = ((float)j / size - 0.5f) * 2.0f;
			Drops[i * size + j].StartPosition.x = x * EmitRadius;
			Drops[i * size + j].StartPosition.y = 10.0f;
			Drops[i * size + j].StartPosition.z = z * EmitRadius;
		}
	}

	if (!strcmp(CurrentRace.GetWeatherName(), "rainy")) {
		Active = true;
		BANKMGR->Load("rain", sndBank::Samples, false, false);
#line 500
		Sound = NEW sndControl("rain:rain");
		Sound->SetGroup(AUDIOMGR->AmbientGroup);
	}
	char name[64];
	formatf(name, sizeof(name), "%s_%s_%s", CurrentRace.GetCityName(), CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
	SetName(name);
	Unknown08 |= 1;
	Load();
}

// 0x0050DA50
void mcRain::Draw()
{
	UpdateAmount();
	if (!Active)
		return;

	int count = 0;
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	int left = NumDrops;
	int batch = NumDrops;
	float invWarp = 1.0f / datTimeManager::GetTimeWarp();
	float seconds = invWarp * datTimeManager::GetSeconds();
	float length = seconds * Length * 2.5f;
	Unknown5960.Zero();
	gfxRenderState::SetTexture(DropTexture);
	vglBegin(gfxLines, NumDrops * 2);
	unsigned int color = PackColor(Color.x, Color.y, Color.z, Color.w * 3.0f);
	for (Drop *drop = Drops; left > 0; drop++) {
		if (count >= batch) {
			batch = left;
			if (batch > 512)
				batch = 512;
			vglEnd();
			vglBegin(gfxLines, batch * 2);
			count = 0;
		}
		Vector3 end = drop->Position;
		Vector3 start = end - drop->Velocity * length;
		vglColor(color);
		vglTexCoord2f(0.2f, 0.2f);
		vgl_VERTEX_VCT1(start.x, start.y, start.z);
		vglTexCoord2f(0.8f, 0.8f);
		vgl_VERTEX_VCT1(end.x, end.y, end.z);
		left--;
		count++;
	}
	vglEnd();
	DrawSplashes();
}
