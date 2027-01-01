// The file name is in the exe. See glows.h for the names.
#include "mclevel/glows.h"

#include <math.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/draw.h"
#include "gfx/dx9pipe.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcgame/pcoptions.h"
#include "mclevel/level.h"
#include "mclevel/light.h"
#include "vector/mathutil.h"
#include "gfx/sprites.h"

#undef GetClassName                                      // a macro of Windows

mcGlow *GLOWS;                                           // 0x006C2640

float mcGlow::DrawDistance = 180.0f;                     // 0x00662E68
static Vector4 White[8];                                 // 0x006C2670
const int MAX_BATCH = 170;                               // road lights in one go
static int MaxNumGlows;                                  // 0x006C2704

// Moves the corners of what DownSample reads, for tests.
static int OffsetLeft;                                   // 0x006C26F0
static int OffsetTop;                                    // 0x006C26F4
static int OffsetRight;                                  // 0x006C26F8
static int OffsetBottom;                                 // 0x006C26FC

// 0x00519FD0
HRESULT DrawPrimitive(D3DPRIMITIVETYPE type, int count, const void *vertices, int stride)
{
	return lpD3DDevice->DrawPrimitiveUP(type, count, vertices, stride);
}

// 0x0051A000
void glowCondition::Reset()
{
	SoftGlowAdd.Set(0.0f, 0.0f, 0.0f, 0.0f);
	SoftGlowMultiply.Set(1.0f, 1.0f, 1.0f, 1.0f);
	SoftGlowScale = 1.0f;
	StarAdd.Set(0.0f, 0.0f, 0.0f, 0.0f);
	StarMultiply.Set(1.0f, 1.0f, 1.0f, 1.0f);
	StarScale = 1.0f;
	ConeAdd.Set(0.0f, 0.0f, 0.0f, 0.0f);
	ConeMultiply.Set(1.0f, 1.0f, 1.0f, 0.0f);
	ConeScale = 1.0f;
	StripeAdd.Set(0.0f, 0.0f, 0.0f, 0.0f);
	StripeMultiply.Set(1.0f, 1.0f, 1.0f, 1.0f);
	StripeScale = 1.0f;
}

// 0x0051A090
glowCondition::glowCondition()
{
	Reset();
}

// 0x0051A0B0
const char *glowCondition::GetClassName()
{
	return "glowCondition";
}

// 0x0051A0C0
void glowCondition::FileIO(datParser &parser)
{
	parser.AddValue("softGlowScale", &SoftGlowScale);
	parser.AddValue("softGlowMultiply", &SoftGlowMultiply);
	parser.AddValue("starScale", &StarScale);
	parser.AddValue("starMultiply", &StarMultiply);
	parser.AddValue("coneScale", &ConeScale);
	parser.AddValue("coneMultiply", &ConeMultiply);
	parser.AddValue("stripeScale", &StripeScale);
	parser.AddValue("stripeMultiply", &StripeMultiply);
}

// 0x0051A190
void glowCondition::SetName(const char *city, const char *condition)
{
	char name[64];
	formatf(name, sizeof(name), "%s_%s", city, condition);
	parFileIO::SetName(name);
}

// 0x0051A1D0
mcGlow::~mcGlow()
{
	delete Bright;
	delete Foggy;
	delete Clear;
	Bright = 0;
	Foggy = 0;
	Clear = 0;
	GLOWS = 0;
}

// 0x0051A220
const char *mcGlow::GetClassName()
{
	return "mcGlow";
}

// 0x0051A230
void mcGlow::Init()
{
	SetName("default");
	Load();
	Unknown0C = 0;
	HeadlightGlow = gfxGetTexture("fx_hlight_glow", false, 0);
	GlowStar = gfxGetTexture("fx_glowstar", false, 0);
	HeadlightStar = gfxGetTexture("fx_hlight_star", false, 0);
	RearlightGlow = gfxGetTexture("fx_rearlight_glow", false, 0);
	RearlightGlow2 = gfxGetTexture("fx_rearlight_glow2", false, 0);
	GlowCone = gfxGetTexture("fx_glowcone", false, 0);
	LightGlow = gfxGetTexture("fxltglow", false, 0);
	DownSamples[0] = gfxCreateRenderTarget(128, 128, 0x80000004, 0);
	DownSamples[1] = gfxCreateRenderTarget(64, 64, 0x80000004, 0);
	DownSamples[2] = gfxCreateRenderTarget(32, 32, 0x80000004, 0);
	DownSamples[3] = gfxCreateRenderTarget(32, 32, 0x80000004, 0);
	DownSamples[4] = gfxCreateRenderTarget(32, 32, 0x80000004, 0);
}

// 0x0051A350
void mcGlow::Free()
{
	gfxReleaseModel(LightReflection);
	gfxReleaseTexture(LightGlow);
	gfxReleaseTexture(GlowCone);
	gfxReleaseTexture(RearlightGlow2);
	gfxReleaseTexture(RearlightGlow);
	gfxReleaseTexture(HeadlightStar);
	gfxReleaseTexture(GlowStar);
	gfxReleaseTexture(HeadlightGlow);
	if (Unknown18C)
		gfxReleaseTexture(Unknown18C);
	for (int i = 0; i < 5; i++) {
		if (DownSamples[i])
			gfxReleaseTexture(DownSamples[i]);
	}
	LightGlow = 0;
	GlowCone = 0;
	RearlightGlow2 = 0;
	RearlightGlow = 0;
	HeadlightStar = 0;
	GlowStar = 0;
	HeadlightGlow = 0;
	GLOWS = 0;
	delete this;
}

// 0x0051A430
void mcGlow::LoadConditions(const char *city, const char *timeOfDay, const char *weather)
{
	char name[128];
	formatf(name, sizeof(name), "%s_%s_%s", city, timeOfDay, weather);
	SetName(name);
	Load();
	Clear->SetName(city, "midnight_clear");
	Clear->Load();
	Foggy->SetName(city, "foggy");
	Foggy->Load();
	Bright->SetName(city, "bright");
	Bright->Load();
}

// 0x0051A4D0
void mcGlow::FreeConditions()
{
	SetName(0);
	Clear->parFileIO::SetName(0);
	Foggy->parFileIO::SetName(0);
	Bright->parFileIO::SetName(0);
}

// 0x0051A500
void mcGlow::FileIO(datParser &parser)
{
	parser.AddValue("sm_distMod", &DistMod);
	parser.AddValue("sm_fov", &Fov);
	parser.AddValue("sm_currentBrightVal", &CurrentBrightVal);
	parser.AddValue("sm_currentFoggyVal", &CurrentFoggyVal);
	parser.AddValue("m_sunColor1", &SunColor1);
	parser.AddValue("m_sunColor2", &SunColor2);
	parser.AddValue("m_sunSize1", &SunSize1);
	parser.AddValue("m_sunSize2", &SunSize2);
	parser.AddValue("m_sunElevation", &SunElevation);
	parser.AddValue("m_sunRot", &SunRot);
	parser.AddValue("m_numDownSamples", &NumDownSamples);
	parser.AddValue("m_tailLightStarSize", &TailLightStarSize);
	parser.AddValue("m_tailLightGlowSize", &TailLightGlowSize);
	parser.AddValue("m_brakeLightStarSize", &BrakeLightStarSize);
	parser.AddValue("m_brakeLightGlowSize", &BrakeLightGlowSize);
	parser.AddValue("m_headLightStarSize", &HeadLightStarSize);
	parser.AddValue("m_headLightGlowSize", &HeadLightGlowSize);
	parser.AddValue("m_headLightColor", &HeadLightColor);
	parser.AddValue("m_turnSignalStarSize", &TurnSignalStarSize);
	parser.AddValue("m_turnSignalGlowSize", &TurnSignalGlowSize);
	parser.AddValue("m_tailLightColor", &TailLightColor);
	parser.AddValue("m_brakeLightColor", &BrakeLightColor);
	parser.AddValue("m_turnSignalColor", &TurnSignalColor);
}

// 0x0051A740
void mcGlow::DownSample(int left, int top, int right, int bottom, glowSample *sample, int count)
{
	memcpy(&Composite, &gfxRenderState::GetComposite(), sizeof(Composite));
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	gfxPipeline::SetViewport(gfxPipeline::VP);
	bool alphaBlend = gfxRenderState::GetAlphaBlend();
	gfxRenderState::SetAlphaBlend(false);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxFrameTexelWidth = 1.0f / gfxPipeline::m_iWidth;
	gfxFrameTexelHeight = 1.0f / gfxPipeline::m_iHeight;
	gfxPipeline::SetRenderTarget(DownSamples[0], 0, 0);
	gfxSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	gfxSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	gfxSetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	gfxSetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
	gfxSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
	gfxSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
	gfxSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
	lpD3DDevice->SetTexture(0, gfxGetFrameTexture());
	gfxPipeline::ClearRect(0, 0, 128, 128, 0x64FF0000, 0.0f);
	gfxDrawRect(5, 5, 69, 69, left + 1, top + 1, right - 1, bottom - 1, 0xFFFFFFFF, 0, 0, 0.0f);

	int last = 64;
	int size = 32;
	int i;
	for (i = 0; size >= 2; i++) {
		if (i >= count)
			break;
		gfxPipeline::SetRenderTarget(DownSamples[i + 1], 0, 0);
		gfxRenderState::SetTexture(DownSamples[i]);
		if (i == 0)
			gfxPipeline::ClearRect(0, 0, 64, 64, 0x64FF0000, 0.0f);
		else
			gfxPipeline::ClearRect(0, 0, 32, 32, 0x64FF0000, 0.0f);
		gfxDrawRect(5, 5, size + 5, size + 5, OffsetLeft + 5, OffsetTop + 5, OffsetRight + last + 5, OffsetBottom + last + 5,
			0xFFFFFFFF, 0, 0, 0.0f);
		last = size;
		size /= 2;
	}
	gfxPipeline::SetRenderTarget(0, 0, 0);
	gfxPipeline::SetViewport(viewport);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetAlphaBlend(alphaBlend);
	sample->Texture = DownSamples[i];
	sample->Left = 6;
	sample->Top = 6;
	sample->Width = last - 2;
	sample->Height = last - 2;
}

// 0x0051B2F0
glowInstance::glowInstance()
{
	Matrix.Identity();
	Directional = false;
	GrowsWithDistance = false;
	Flags = 0;
	StarColor.Set(1.0f);
	SoftGlowColor.Set(1.0f);
	ConeColor.Set(1.0f);
	StripeColor.Set(1.0f);
	StarSize = 1.0f;
	SoftGlowSize = 1.0f;
	ConeSize = 1.0f;
	Unknown94 = 1.0f;
	StripeWidth = 1.0f;
	StripeHeight = 1.0f;
	RoadColor.Set(1.0f);
	RoadLength = 10.0f;
	RoadWidth = 2.0f;
	RoadOffset = 0.0f;
	StarOffset = 0.0f;
	SoftGlowOffset = 0.0f;
	ConeOffset = 0.0f;
	InCity = false;
	Scale = 1.0f;
	Intensity = 1.0f;
	Distance = 0.0f;
}

// 0x0051B3D0
void glowCondition::Average(const glowCondition &a, const glowCondition &b)
{
	SoftGlowAdd.Add(a.SoftGlowAdd, b.SoftGlowAdd);
	SoftGlowAdd.Scale(0.5f);
	SoftGlowMultiply.Add(a.SoftGlowMultiply, b.SoftGlowMultiply);
	SoftGlowMultiply.Scale(0.5f);
	SoftGlowScale = (a.SoftGlowScale + b.SoftGlowScale) * 0.5f;
	StarAdd.Add(a.StarAdd, b.StarAdd);
	StarAdd.Scale(0.5f);
	StarMultiply.Add(a.StarMultiply, b.StarMultiply);
	StarMultiply.Scale(0.5f);
	StarScale = (a.StarScale + b.StarScale) * 0.5f;
	ConeAdd.Add(a.ConeAdd, b.ConeAdd);
	ConeAdd.Scale(0.5f);
	ConeMultiply.Add(a.ConeMultiply, b.ConeMultiply);
	ConeMultiply.Scale(0.5f);
	ConeScale = (a.ConeScale + b.ConeScale) * 0.5f;
	StripeAdd.Add(a.StripeAdd, b.StripeAdd);
	StripeAdd.Scale(0.5f);
	StripeMultiply.Add(a.StripeMultiply, b.StripeMultiply);
	StripeMultiply.Scale(0.5f);
	StripeScale = (a.StripeScale + b.StripeScale) * 0.5f;
}

// 0x0051B720
void glowCondition::Lerp(float t, const glowCondition &a, const glowCondition &b)
{
	SoftGlowAdd.Lerp(t, a.SoftGlowAdd, b.SoftGlowAdd);
	SoftGlowMultiply.Lerp(t, a.SoftGlowMultiply, b.SoftGlowMultiply);
	SoftGlowScale = ::Lerp(t, a.SoftGlowScale, b.SoftGlowScale);
	StarAdd.Lerp(t, a.StarAdd, b.StarAdd);
	StarMultiply.Lerp(t, a.StarMultiply, b.StarMultiply);
	StarScale = ::Lerp(t, a.StarScale, b.StarScale);
	ConeAdd.Lerp(t, a.ConeAdd, b.ConeAdd);
	ConeMultiply.Lerp(t, a.ConeMultiply, b.ConeMultiply);
	ConeScale = ::Lerp(t, a.ConeScale, b.ConeScale);
	StripeAdd.Lerp(t, a.StripeAdd, b.StripeAdd);
	StripeMultiply.Lerp(t, a.StripeMultiply, b.StripeMultiply);
	StripeScale = ::Lerp(t, a.StripeScale, b.StripeScale);
}


// 0x0051B9D0
void mcGlow::Add(const glowInstance &glow)
{
	if (NumGlows > MaxNumGlows)
		MaxNumGlows = NumGlows;
	if (NumGlows >= 350)
		return;
	if (glow.Intensity <= 0.0f)
		return;
	Glows[NumGlows].Matrix = glow.Matrix;
	Glows[NumGlows].Directional = glow.Directional;
	Glows[NumGlows].GrowsWithDistance = glow.GrowsWithDistance;
	Glows[NumGlows].Flags = glow.Flags;
	Glows[NumGlows].StarColor = glow.StarColor;
	Glows[NumGlows].SoftGlowColor = glow.SoftGlowColor;
	Glows[NumGlows].ConeColor = glow.ConeColor;
	Glows[NumGlows].StripeColor.x = glow.StarColor.x * 0.125f;
	Glows[NumGlows].StripeColor.y = glow.StarColor.y * 0.15f;
	Glows[NumGlows].StripeColor.z = glow.StarColor.z * 0.5f;
	Glows[NumGlows].RoadColor = glow.RoadColor;
	Glows[NumGlows].StarSize = glow.StarSize;
	Glows[NumGlows].SoftGlowSize = glow.SoftGlowSize;
	Glows[NumGlows].ConeSize = glow.ConeSize;
	Glows[NumGlows].Unknown94 = glow.Unknown94;
	Glows[NumGlows].StripeWidth = glow.StripeWidth;
	Glows[NumGlows].StripeHeight = glow.StripeHeight;
	Glows[NumGlows].RoadWidth = glow.RoadWidth;
	Glows[NumGlows].RoadLength = glow.RoadLength;
	Glows[NumGlows].RoadOffset = glow.RoadOffset;
	Glows[NumGlows].StarOffset = glow.StarOffset;
	Glows[NumGlows].SoftGlowOffset = glow.SoftGlowOffset;
	Glows[NumGlows].ConeOffset = glow.ConeOffset;
	Glows[NumGlows].InCity = glow.InCity;
	Glows[NumGlows].Scale = glow.Scale;
	Glows[NumGlows].Intensity = glow.Intensity;
	Glows[NumGlows].Distance = glow.Distance;
	if (Glows[NumGlows].InCity && (Glows[NumGlows].Flags & glowInstance::STAR))
		NumCityStars++;
	else if (Glows[NumGlows].Flags & glowInstance::STAR)
		NumStars++;
	if (Glows[NumGlows].Flags & glowInstance::SOFT_GLOW)
		NumSoftGlows++;
	if (Glows[NumGlows].Flags & glowInstance::CONE)
		NumCones++;
	if (Glows[NumGlows].Flags & glowInstance::STRIPE)
		NumStripes++;
	if (Glows[NumGlows].Flags & glowInstance::ROAD)
		NumRoadLights++;
	NumGlows++;
}

// 0x0051BD20
void mcGlow::DrawRoadLights()
{
	if (NumRoadLights)
		gfxRenderState::SetWorld(M34_IDENTITY);
	if (NumRoadLights) {
		int count = 0;
		int batch = NumRoadLights;
		if (batch >= MAX_BATCH)
			batch = MAX_BATCH;
		int drawn = 0;
		gfxRenderState::SetTexture(LightGlow);
		gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxRenderState::SetZWriteEnable(false);
		vglBegin(gfxTriangles, batch * 6);
		for (int i = 0; i < NumGlows; i++) {
			const glowInstance &glow = Glows[i];
			if (!(glow.Flags & glowInstance::ROAD))
				continue;
			if (count >= batch) {
				batch = NumRoadLights - drawn;
				if (batch >= MAX_BATCH)
					batch = MAX_BATCH;
				else if (batch == 0)
					break;
				vglEnd();
				vglBegin(gfxTriangles, batch * 6);
				count = 0;
			}
			Vector3 position(glow.Matrix.d.x, glow.RoadOffset, glow.Matrix.d.z);
			if (Camera.d.y < glow.RoadOffset)
				position.y = -10000.0f;
			float length = glow.RoadLength;
			float width = glow.RoadWidth;
			float height = ::Lerp(fabsf(Camera.c.y), length, width);
			Vector3 right, up;
			right.Scale(Camera.a, width);
			up.Scale(Camera.b, height);
			float alpha = Clamp(1.0f - glow.Distance / LEVEL->Conditions.ReflDist, 0.0f, 1.0f);
			if (glow.Directional)
				vglColor4f(glow.RoadColor.x, glow.RoadColor.y, glow.RoadColor.z, glow.Intensity * glow.RoadColor.w * alpha);
			else
				vglColor4f(glow.RoadColor.x, glow.RoadColor.y, glow.RoadColor.z, alpha * glow.RoadColor.w);
			vglTexCoord2f(1.0f, 0.0f);
			vgl_VERTEX_VCT1(position - right - up);
			vglTexCoord2f(1.0f, 1.0f);
			vgl_VERTEX_VCT1(position + right - up);
			vglTexCoord2f(0.0f, 1.0f);
			vgl_VERTEX_VCT1(position + right);
			vglTexCoord2f(1.0f, 0.0f);
			vgl_VERTEX_VCT1(position - right - up);
			vglTexCoord2f(0.0f, 1.0f);
			vgl_VERTEX_VCT1(position + right);
			vglTexCoord2f(0.0f, 0.0f);
			vgl_VERTEX_VCT1(position - right);
			drawn++;
			count++;
		}
		vglEnd();
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	}
	NumRoadLights = 0;
}

// 0x0051C1F0
void mcGlow::ComputeIntensity(glowInstance &glow)
{
	Vector3 toCamera;
	toCamera.Subtract(Camera.d, glow.Matrix.d);
	toCamera.Normalize();
	float facing;
	if (glow.Directional) {
		float dot = toCamera.Dot(glow.Matrix.c);
		dot *= -1.0f;
		dot -= Fov;
		if (dot < 0.0f)
			dot = 0.0f;
		facing = dot / (1.0f - Fov);
		if (facing <= 0.0f) {
			glow.Intensity = 0.0f;
			return;
		}
	} else {
		facing = 1.0f;
	}
	float size = glow.GrowsWithDistance ? Max(facing, 0.25f) : 1.0f;
	float distance = glow.Distance;
	size *= Clamp(distance * 0.025f, 1.0f, 1000000.0f);
	float intensity = facing;
	float half = DrawDistance * 0.5f;
	if (distance > half)
		intensity = (1.0f - Clamp((distance - half) / half, 0.0f, 1.0f)) * facing;
	if (intensity > 1.0f)
		intensity = 1.0f;
	glow.Intensity = intensity;
	glow.Scale = size;
	toCamera.Scale(0.5f);
	glow.Matrix.d.Add(toCamera);
}

// 0x0051C3F0
void mcGlow::DrawBeam(const Matrix34 &matrix, Vector4 color)
{
	glowInstance glow;
	glow.Matrix = matrix;
	glow.Distance = matrix.d.Dist(Camera.d);
	glow.SoftGlowColor = color;
	glow.StarColor = color;
	glow.StripeColor.Set(0.15f, 0.15f, 0.45f, 1.0f);
	glow.Directional = true;
	glow.InCity = false;
	glow.GrowsWithDistance = false;
	glow.SoftGlowSize = 5.0f;
	glow.StarSize = 5.0f;
	glow.StripeWidth = 20.0f;
	glow.StripeHeight = 0.5f;
	glow.Intensity = 1.0f;
	glow.Scale = 1.0f;
	glow.Flags = glowInstance::STAR | glowInstance::SOFT_GLOW;
	float fov = Fov;
	Fov = 0.0f;
	float distMod = DistMod;
	DistMod = 0.0f;
	ComputeIntensity(glow);
	Add(glow);

	glow.Matrix = matrix;
	glow.Distance = matrix.d.Dist(Camera.d);
	glow.SoftGlowColor = color;
	glow.StarColor = color;
	glow.StripeColor.Set(0.15f, 0.15f, 0.45f, 1.0f);
	glow.Directional = true;
	glow.InCity = false;
	glow.GrowsWithDistance = true;
	glow.SoftGlowSize = 20.0f;
	glow.StarSize = 10.0f;
	glow.StripeWidth = 20.0f;
	glow.StripeHeight = 0.2f;
	glow.Intensity = 1.0f;
	glow.Scale = 1.0f;
	glow.Flags = glowInstance::STAR | glowInstance::SOFT_GLOW | glowInstance::STRIPE;
	Fov = 0.9f;
	ComputeIntensity(glow);
	Add(glow);
	Fov = fov;
	DistMod = distMod;
}

// 0x0051C720
void mcGlow::AddBrightGlow(const Matrix34 &matrix, const Vector4 &color)
{
	glowInstance glow;
	glow.Distance = matrix.d.Dist(Camera.d);
	glow.SoftGlowColor = color;
	glow.StarColor = color;
	glow.StripeColor.Set(0.15f, 0.15f, 0.45f, 1.0f);
	glow.Directional = true;
	glow.InCity = false;
	glow.GrowsWithDistance = false;
	glow.SoftGlowSize = 1.0f;
	glow.StarSize = 1.0f;
	glow.StripeWidth = 5.0f;
	glow.StripeHeight = 0.2f;
	glow.Intensity = 1.0f;
	glow.Matrix = matrix;
	glow.Scale = 1.0f;
	glow.Flags = glowInstance::STAR | glowInstance::SOFT_GLOW | glowInstance::STRIPE;
	float fov = Fov;
	Fov = 0.7f;
	ComputeIntensity(glow);
	Add(glow);
	Fov = fov;
}

// 0x0051C8D0
void mcGlow::AddHeadlights(const Matrix34 &car, const Matrix34 *lights, int count, const Vector4 *colors, bool unknown)
{
	if (!Unknown192)
		return;
	glowInstance glow;
	float distance = car.d.Dist(Camera.d);
	for (int i = 0; i < count; i++) {
		glow.Distance = distance;
		glow.SoftGlowColor = colors[i];
		glow.SoftGlowColor.Multiply(HeadLightColor);
		glow.StarColor = colors[i];
		glow.StarColor.Multiply(HeadLightColor);
		glow.StripeColor.Set(0.15f, 0.15f, 0.45f, 1.0f);
		glow.Directional = true;
		glow.InCity = false;
		glow.GrowsWithDistance = false;
		glow.SoftGlowSize = HeadLightGlowSize;
		glow.StarSize = HeadLightStarSize;
		glow.StripeWidth = 5.0f;
		glow.StripeHeight = 0.075f;
		glow.Intensity = 1.0f;
		glow.Matrix.Dot(lights[i], car);
		glow.Scale = 1.0f;
		glow.Flags = glowInstance::STAR | glowInstance::SOFT_GLOW | glowInstance::STRIPE;
		if (unknown)
			glow.Flags |= 0x20;
		float fov = Fov;
		Fov = 0.4f;
		float drawDistance = DrawDistance;
		DrawDistance = 300.0f;
		ComputeIntensity(glow);
		Add(glow);
		DrawDistance = drawDistance;
		Fov = fov;
	}
}

// 0x0051CB30
void mcGlow::AddGlow(const Matrix34 &matrix, const Vector4 &color, float size, bool directional, int flags, float roadWidth, float roadLength, float roadOffset)
{
	glowInstance glow;
	glow.Matrix = matrix;
	glow.Distance = matrix.d.Dist(Camera.d);
	glow.SoftGlowColor = color;
	glow.StarColor = color;
	glow.StripeColor = color;
	glow.RoadColor = color;
	glow.Directional = directional;
	glow.InCity = false;
	glow.GrowsWithDistance = false;
	glow.SoftGlowSize = size;
	glow.StarSize = size;
	glow.StripeWidth = 5.0f;
	glow.StripeHeight = 0.025f;
	glow.Intensity = 1.0f;
	glow.Scale = 1.0f;
	glow.Flags = flags;
	glow.RoadLength = roadLength;
	glow.RoadWidth = roadWidth;
	glow.RoadOffset = roadOffset;
	ComputeIntensity(glow);
	Add(glow);
}

// 0x0051CD10
void mcGlow::AddGlow(const Matrix34 &matrix, const Vector4 &color)
{
	glowInstance glow;
	glow.Matrix = matrix;
	glow.Distance = matrix.d.Dist(Camera.d);
	glow.SoftGlowColor = color;
	glow.StarColor = color;
	glow.StripeColor = color;
	glow.Directional = true;
	glow.InCity = false;
	glow.GrowsWithDistance = false;
	glow.SoftGlowSize = 1.0f;
	glow.StarSize = 1.0f;
	glow.StripeWidth = 5.0f;
	glow.StripeHeight = 0.025f;
	glow.Intensity = 1.0f;
	glow.Scale = 1.0f;
	glow.Flags = glowInstance::STAR | glowInstance::SOFT_GLOW;
	ComputeIntensity(glow);
	Add(glow);
}

// 0x0051CE90
void mcGlow::AddHeadlights(const Matrix34 &car, const Matrix34 *lights, int count)
{
	AddHeadlights(car, lights, count, White, false);
}

// 0x0051CEB0
void mcGlow::UpdateCamera()
{
	gfxRenderState::GetCamera().ToMatrix34(Camera);
}

// 0x0051CED0
void mcGlow::AddRoadLights(gfxTexture *, const Matrix34 &car, int count, const Matrix34 *lights, float width, float length, float offset, const Vector4 &color, bool directional)
{
	glowInstance glow;
	for (int i = 0; i < count; i++) {
		glow.Directional = directional;
		glow.InCity = false;
		glow.GrowsWithDistance = true;
		glow.Intensity = 1.0f;
		glow.Matrix.Dot(lights[i], car);
		glow.Distance = glow.Matrix.d.Dist(Camera.d);
		if (glow.Distance < LEVEL->Conditions.ReflDist) {
			glow.Flags = glowInstance::ROAD;
			glow.RoadColor = color;
			glow.RoadLength = length;
			glow.RoadWidth = width;
			glow.RoadOffset = offset;
			ComputeIntensity(glow);
			Add(glow);
		}
	}
}

// 0x0051D020
void mcGlow::AddLights(gfxTexture *, const Matrix34 &car, int count, const Matrix34 *lights, float size, const Vector4 &color, bool grow, bool, bool)
{
	glowInstance glow;
	float distance = car.d.Dist(Camera.d);
	for (int i = 0; i < count; i++) {
		glow.Distance = distance;
		glow.SoftGlowColor = color;
		glow.StarColor = color;
		glow.StripeColor.Set(0.15f, 0.15f, 0.45f, 1.0f);
		glow.Directional = true;
		glow.InCity = false;
		glow.GrowsWithDistance = grow;
		glow.SoftGlowSize = size;
		glow.StarSize = size;
		glow.StripeWidth = 5.0f;
		glow.StripeHeight = 0.025f;
		glow.Intensity = 1.0f;
		glow.Matrix.Dot(lights[i], car);
		glow.Flags = glowInstance::STAR | glowInstance::SOFT_GLOW | glowInstance::STRIPE;
		ComputeIntensity(glow);
		Add(glow);
	}
}

// 0x0051D1B0
glowCondition::glowCondition(const char *city, const char *condition)
{
	SetName(city, condition);
	Reset();
	SoftGlowAdd.Set(0.0f, 0.0f, 0.0f, 0.0f);
	SoftGlowMultiply.Set(1.0f, 1.0f, 1.0f, 1.0f);
	SoftGlowScale = 1.0f;
	StarAdd.Set(0.0f, 0.0f, 0.0f, 0.0f);
	StarMultiply.Set(1.0f, 1.0f, 1.0f, 1.0f);
	StarScale = 1.0f;
	ConeAdd.Set(0.0f, 0.0f, 0.0f, 0.0f);
	ConeMultiply.Set(1.0f, 1.0f, 1.0f, 0.0f);
	ConeScale = 1.0f;
	StripeAdd.Set(0.0f, 0.0f, 0.0f, 0.0f);
	StripeMultiply.Set(1.0f, 1.0f, 1.0f, 1.0f);
	StripeScale = 1.0f;
}

// 0x0051D270
mcGlow::mcGlow()
{
	GLOWS = this;
	CurrentFoggyVal = 0.0f;
	CurrentBrightVal = 0.0f;
	NumStars = 0;
	NumSoftGlows = 0;
	NumCones = 0;
	NumCityStars = 0;
	NumStripes = 0;
	NumGlows = 0;
	NumDrawn = 0;
	NumRoadLights = 0;
#line 179
	Clear = NEW glowCondition("test2", "midnight_clear");
	Foggy = NEW glowCondition("test2", "foggy");
	Bright = NEW glowCondition("test2", "bright");
	SunColor1.Set(0.0f, 1.0f, 0.0f, 1.0f);
	SunColor2.Set(0.0f, 1.0f, 0.0f, 1.0f);
	SunSize1 = 40.0f;
	SunSize2 = 110.0f;
	SunRot = 0.279f;
	SunElevation = 0.139f;
	NumDownSamples = 4;
	for (int i = 0; i < 5; i++)
		DownSamples[i] = 0;
	Camera.Set(M34_IDENTITY);
	memcpy(&Composite, &M44_IDENTITY, sizeof(Composite));
	UnknownFC = true;
	Unknown100 = 0;
	HeadlightGlow = 0;
	HeadlightStar = 0;
	RearlightGlow = 0;
	RearlightGlow2 = 0;
	GlowCone = 0;
	GlowStar = 0;
	LightGlow = 0;
	LightReflection = gfxGetModel("model", "light_reflection", 0, 0x112);
	TailLightStarSize = 0.35f;
	TailLightGlowSize = 0.35f;
	BrakeLightStarSize = 0.35f;
	BrakeLightGlowSize = 0.35f;
	TurnSignalStarSize = 0.35f;
	TurnSignalGlowSize = 0.35f;
	HeadLightStarSize = 0.08f;
	HeadLightGlowSize = 0.74f;
	TailLightColor.Set(0.75f, 0.2f, 0.2f, 1.0f);
	BrakeLightColor.Set(1.0f, 0.15f, 0.15f, 1.0f);
	TurnSignalColor.Set(0.8f, 0.6f, 0.1f, 1.0f);
	HeadLightColor.Set(1.0f);
	DistMod = 1.0f;
	Unknown18C = 0;
	Unknown190 = false;
	Unknown191 = false;
	Fov = 0.4f;
	Unknown192 = true;
	for (int j = 0; j < 8; j++)
		White[j].Set(1.0f, 1.0f, 1.0f, 1.0f);
}

// 0x0051E160
void glowCondition::Blend(float foggy, float bright, const glowCondition &clear, const glowCondition &foggyCondition, const glowCondition &brightCondition)
{
	glowCondition a;
	glowCondition b;
	a.Lerp(foggy, clear, foggyCondition);
	b.Lerp(bright, clear, brightCondition);
	Average(a, b);
}

// 0x0051E200
void mcGlow::AddCityLight(const Matrix34 &matrix, const mcLightType *type, bool on)
{
	glowInstance glow;
	Matrix34 offset;
	offset.Identity();
	glow.Matrix.Dot(matrix, offset);
	Vector3 target;
	target.Set(glow.Matrix.d.x + 0.001f, glow.Matrix.d.y - 1.0f, glow.Matrix.d.z);
	glow.Matrix.LookAt(target);
	if (on)
		glow.Distance = glow.Matrix.d.Dist(Camera.d);
	else
		glow.Distance = 0.0f;
	glow.SetOffsets(type->FlareOffset, type->GlowOffset, type->ConeOffset);
	glow.SoftGlowColor = type->GlowColor;
	glow.StarColor = type->FlareColor;
	glow.ConeColor = type->ConeColor;
	glow.ConeSize = type->ConeSize;
	glow.Unknown94 = type->ConeSize;
	glow.InCity = true;
	glow.Directional = false;
	glow.GrowsWithDistance = false;
	glow.SoftGlowSize = 1.0f;
	glow.StarSize = LEVEL->Conditions.FlareSize;
	glow.SoftGlowSize = LEVEL->Conditions.LightGlowSize;
	glow.Intensity = 1.0f;
	glow.Scale = 1.0f;
	glow.Flags = 0;
	if (type->DrawFlare)
		glow.Flags |= glowInstance::STAR;
	if (type->DrawGlow)
		glow.Flags |= glowInstance::SOFT_GLOW;
	if (type->DrawCone)
		glow.Flags |= glowInstance::CONE;
	float distMod = DistMod;
	if (!on)
		DistMod = 0.0f;
	float fov = Fov;
	Fov = 0.0f;
	ComputeIntensity(glow);
	Add(glow);
	Fov = fov;
	DistMod = distMod;
}

// 0x0051EF30
void mcGlow::AddBrakeLights(const Matrix34 &car, const Matrix34 *lights, int count, int)
{
	if (Unknown192) {
		glowInstance glow;
		float distance = car.d.Dist(Camera.d);
		for (int i = 0; i < count; i++) {
			glow.Distance = distance;
			glow.SoftGlowColor = BrakeLightColor;
			glow.StarColor = BrakeLightColor;
			glow.Directional = true;
			glow.GrowsWithDistance = false;
			glow.SoftGlowSize = BrakeLightGlowSize;
			glow.StarSize = BrakeLightStarSize;
			glow.Intensity = 1.0f;
			glow.Matrix.Dot(lights[i], car);
			glow.Scale = 1.0f;
			glow.Flags = glowInstance::STAR | glowInstance::SOFT_GLOW | 0x20;
			float drawDistance = DrawDistance;
			DrawDistance = 300.0f;
			ComputeIntensity(glow);
			DrawDistance = drawDistance;
			Add(glow);
		}
	} else if (Unknown191) {
		for (int i = 0; i < count; i++) {
			float intensity = 1.0f - Clamp(car.d.Dist(Camera.d) / DrawDistance, 0.0f, 1.0f);
			Vector4 color(intensity, intensity, intensity, intensity);
			Matrix34 matrix;
			matrix.Dot(lights[i], car);
			DrawFlare(matrix, color, 0.75f, 0.1f, RearlightGlow, 10000);
		}
		gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	} else {
		float fov = Fov;
		Fov = 0.0f;
		Vector4 color(1.0f, 1.0f, 1.0f, 1.0f);
		AddLights(RearlightGlow, car, count, lights, 0.5f, color, false, true, true);
		Fov = fov;
	}
}

// 0x0051F4E0
void mcGlow::AddTailLights(const Matrix34 &car, const Matrix34 *lights, int count)
{
	AddTailLights(car, lights, count, 0.0f, 0);
}

// 0x0051F500
void mcGlow::AddBrakeLights(const Matrix34 &car, const Matrix34 *lights, int count)
{
	AddBrakeLights(car, lights, count, 0);
}
