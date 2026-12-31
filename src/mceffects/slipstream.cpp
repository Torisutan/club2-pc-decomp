// The trails behind a car in a slipstream, and the smoke of a burnout. The file name and the names are ours.
#include "mceffects/slipstream.h"
#include "mceffects/swptx.h"

#include "data/parser.h"
#include "gfx/texture.h"
#include "swptx/birth.h"
#include "swptx/system.h"

// 0x00513F10
mcSlipstreamEffect::~mcSlipstreamEffect()
{
	gfxReleaseTexture(TrailTexture);
	gfxReleaseTexture(SmokeTexture);
	Smoke->Rule->Release();
	if (Smoke)
		SWPTX->Remove(Smoke);
}

// 0x00513F50
void mcSlipstreamEffect::FileIO(datParser &parser)
{
	parser.AddValue("smokeSize", &SmokeSize);
	parser.AddValue("smokeStartColor", &SmokeStartColor);
	parser.AddValue("smokeEndColor", &SmokeEndColor);
}

// 0x00513FA0
void mcSlipstreamEffect::Reset()
{
	Alpha = 0.0f;
	Smoke->Reset();
}

// 0x00513FC0
void mcSlipstreamEffect::Init(vehCarSim *carSim)
{
	CarSim = carSim;
	Smoke = SWPTX->Add("tune/effects/burnout", NumParticles);
	Unknown118 = 0;
	TrailTexture = 0;
	TrailTexture = gfxGetTexture("fx_smoke_turbocharge", true, 0);
	SmokeTexture = 0;
	SmokeTexture = gfxGetTexture("fx_smoke_particle", true, 0);
	if (SmokeTexture)
		Smoke->Rule->SetTexture(SmokeTexture, 1, 1);
	Unknown11C = 0;
	Alpha = 0.0f;
}

// 0x00514050
void mcSlipstreamEffect::AddTrail(const Matrix34 &matrix)
{
	Trails[NumTrails].Set(matrix);
	NumTrails++;
}

// 0x005140C0
void mcSlipstreamEffect::SetAlpha(float alpha)
{
	if (alpha < 0.0f)
		Alpha = 0.0f;
	else if (alpha > 1.0f)
		Alpha = 1.0f;
	else
		Alpha = alpha;
}

// 0x00514780
mcSlipstreamEffect::mcSlipstreamEffect()
{
	Smoke = 0;
	BurnoutTime = 0.0f;
	BirthCount = 0.0f;
	AlwaysOn = false;
	NumTrails = 0;
	TrailTexture = 0;
	SmokeTexture = 0;
	SmokeStartColor.Set(0.5f, 0.5f, 0.54f, 0.96f);
	SmokeEndColor.Set(0.0f, 0.0f, 0.46f, 0.2f);
	SmokeSize = 0.2f;
	for (int i = 0; i < MaxTrails; i++)
		Next[i] = 0;
	TextureOffset = 0.0f;
	Unknown0D7C = 0;
	TrailLength = 32;
}
