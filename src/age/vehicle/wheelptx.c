// Names: see wheelptx.h. #line gives an allocation its original line number, which the exe holds.
#include "wheelptx.h"
#include "sim.h"
#include "wheel.h"
#include "core/new.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "fx/birth.h"
#include "gfx/texture.h"
#include "ph/material.h"
#include "vector/mathutil.h"

const char *vehWheelPtx::TexName = "ptx_wheel";
const char *vehWheelPtx::PtxName[RuleCount] = { "dirt", "dust", "grass", "leaf", "smoke", "snow", "splash", "rock" };
asBirthRule *vehWheelPtx::Rule[RuleCount];

// 0x005670E0
vehWheelPtx::~vehWheelPtx()
{
}

// 0x00567100
void vehWheelPtx::ConstructClass(const char *name)
{
	if (Rule[0])
		return;

	for (int i = 0; i < RuleCount; i++) {
#line 37
		asBirthRule *rule = NEW asBirthRule;
		bool loaded = false;
		if (name) {
			char fileName[64];
			formatf(fileName, sizeof(fileName), "%s_%s", PtxName[i], name);
			rule->SetName(fileName);
			loaded = rule->parFileIO::Load();
		}
		rule->SetName(PtxName[i]);
		if (!loaded)
			rule->parFileIO::Load();
		Rule[i] = rule;
	}
}

// 0x005671B0
void vehWheelPtx::DestroyClass()
{
	for (int i = 0; i < RuleCount; i++) {
		if (Rule[i]) {
			delete Rule[i];
			Rule[i] = 0;
		}
	}
	TexName = "ptx_wheel";
}

// 0x005671E0
void vehWheelPtx::Reset()
{
	SpewCount[SLIDING] = 0.0f;
	SpewCount[ROLLING] = 0.0f;
	Particles.Reset();
}

// 0x00567200
void vehWheelPtx::Init(vehSim *carSim, const char *texName)
{
	CarSim = carSim;
	gfxTexture *texture;
	if (texName)
		texture = gfxGetTexture(texName, true, false);
	else
		texture = gfxGetTexture(TexName, true, false);
	if (texture) {
		Particles.Init(MaxParticles, (int)(texture->Width / 32.0f), (int)(texture->Height / 32.0f), 4, 0);
		Particles.DrawMask = 1;
		Particles.SetTexture(texture, false);
	} else
		Warningf("vehWheelPtx::Init() - Texture %s not found, deactivating...", TexName);
}

// 0x00567620
vehWheelPtx::vehWheelPtx()
{
	Reset();
}

// 0x00567660
void vehWheelPtx::UpdateWheel(vehWheel *wheel)
{
	const lvlMaterial *material = wheel->Material;
	if (!material)
		return;

	int rule = material->GetPtxIndex(SLIDING);
	if (rule >= 0 && rule < RuleCount && material->GetPtxThreshold(SLIDING) <= wheel->Slip && rule != RULE_SPLASH)
		Blast(wheel, rule, SLIDING);

	material = wheel->Material;
	rule = material->GetPtxIndex(ROLLING);
	float load = wheel->SuspensionDisp < 0.0f ? 0.0f : wheel->SuspensionDisp / wheel->SuspensionLimit;
	if (rule >= 0 && rule < RuleCount && load >= material->GetPtxThreshold(ROLLING) && wheel->Slip > 0.0f && rule != RULE_SPLASH)
		Blast(wheel, rule, ROLLING);
}

// 0x00567720
void vehWheelPtx::Update()
{
	for (int i = 0; i < CarSim->WheelCount; i++)
		UpdateWheel(&CarSim->Wheels[i]);
	Particles.SetCullSphere(CarSim->GetMatrix().d, 20.0f);
}
