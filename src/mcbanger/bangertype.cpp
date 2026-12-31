// The file name is in the exe, next to its allocations. #line gives an allocation its original line number.
#include "mcbanger/bangertype.h"
#include "core/new.h"
#include "core/output.h"
#include "cranimation/animation.h"
#include "cranimation/skeldata.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "gfx/model.h"
#include "gfx/texture.h"
#include "mcaudio/impactsound.h"
#include "mcaudio/mcsoundfx.h"
#include "mcbanger/banger.h"
#include "mceffects/swptx.h"
#include "swptx/system.h"

// 0x0047A3B0
void mcBangerType::Init(const char *name)
{
	SetName(name);
	Animated = true;
#line 173 "bangertype.cpp"
	Skeleton = NEW crSkeletonData;
	if (Skeleton->Load(GetName())) {
		Animation = crAnimation::Create(GetName(), true);
	} else {
		delete Skeleton;
		Skeleton = 0;
		Animated = false;
		Warningf("load %s animation failed\n", Name);
	}
	TranslationDOF = 3;
	TranslationDir.Set(0.0f, 1.0f, 0.0f);
	RotationDOF = 3;
	RotationDir.Set(0.0f, 1.0f, 0.0f);
	UnknownAxis108.Set(-1.0f, 0.0f, 0.0f);
	UnknownAxis114.Set(0.0f, 0.0f, 1.0f);
	RotationLim = 0.48f * PI;
	RotationRestore = 4.0f;
}

// 0x0047A5C0
void mcBangerType::LoadTune(const char *folder, const char *subFolder)
{
	char path[256];
	formatf(path, sizeof(path), "%s/%s", folder, subFolder);
	Stream *stream = ASSETP->Open(path, Name, "bangerData", true, true);
	if (!stream)
		return;
	datTokenizer tokenizer(subFolder, stream);
	tokenizer.CheckToken("ImpactThreshold");
	if (tokenizer.CheckToken("DefaultAnimSpeed"))
		AnimSpeed = tokenizer.GetFloat();
#line 698
	BreakSound = NEW mcTimedSoundFx;
	ImpactSound = NEW mcImpactSoundFx;
	BumpSound = NEW mcImpactSoundFx;
	ParticleSound = NEW mcTimedSoundFx;
	LockPitch = 0;
	if (tokenizer.CheckToken("BreakSound") && tokenizer.CheckToken("{")) {
		BreakSound->Load(tokenizer);
		if (tokenizer.CheckToken("LockPitch"))
			LockPitch = LOCK_BREAK_PITCH;
	}
	tokenizer.CheckToken("}");
	if (tokenizer.CheckToken("ImpactSound") && tokenizer.CheckToken("{")) {
		ImpactSound->Load(tokenizer);
		if (tokenizer.CheckToken("LockPitch"))
			LockPitch |= LOCK_IMPACT_PITCH;
	}
	tokenizer.CheckToken("}");
	if (tokenizer.CheckToken("BumpSound") && tokenizer.CheckToken("{")) {
		BumpSound->Load(tokenizer);
		if (tokenizer.CheckToken("LockPitch"))
			LockPitch |= LOCK_BUMP_PITCH;
	}
	tokenizer.CheckToken("}");
	if (tokenizer.CheckToken("SparkSound") && tokenizer.CheckToken("{") || tokenizer.CheckToken("ParticleSound") && tokenizer.CheckToken("{"))
		ParticleSound->Load(tokenizer);
	tokenizer.CheckToken("}");
	stream->Close();
}

// 0x0047A8B0
mcBangerType::mcBangerType()
{
	RefCount = 0;
	Name = 0;
	Animated = false;
	Skeleton = 0;
	Animation = 0;
	NumParts = 0;
	Parts = 0;
	Obstacle = false;
	FixedObject = false;
	GfxOnly = false;
	Drivable = false;
	Far = false;
	for (int i = 0; i < MaxParticles; i++) {
		ParticleModels[i] = 0;
		ParticleTextures[i] = 0;
		ParticleOffsets[i].Zero();
		BirthRules[i] = 0;
	}
	NumParticles = 0;
	TranslationDOF = 0;
	TranslationDir.Zero();
	Constrained = false;
	RotationDOF = 0;
	RotationDir.Zero();
	UnknownAxis108.Zero();
	UnknownAxis114.Zero();
	RotationLim = 0.48f * PI;
	RotationRestore = 4.0f;
	BreakSound = 0;
	ImpactSound = 0;
	BumpSound = 0;
	ParticleSound = 0;
	LockPitch = 0;
	Effects = 0;
	Spark = 0;
	Glass = 0;
	AnimSpeed = 1.0f;
}

// 0x0047A9D0
mcBangerType::~mcBangerType()
{
	if (Glass && Glass->Texture)
		Glass->Texture->Release();
	if (Glass)
		delete Glass;
	delete Spark;
	delete ParticleSound;
	delete BumpSound;
	delete ImpactSound;
	delete BreakSound;
	int i;
	for (i = 0; i < MaxParticles; i++) {
		if (BirthRules[i] && BirthRules[i]->Release())
			BirthRules[i] = 0;
		if (ParticleModels[i])
			gfxReleaseModel(ParticleModels[i]);
	}
	if (BANGERPTX) {
		SWPTX->Remove(BANGERPTX);
		BANGERPTX = 0;
	}
	for (i = 0; i < NumParts; i++)
		delete Parts[i];
	delete[] Parts;
	NumParts = 0;
	Parts = 0;
	if (Animation)
		Animation->Release();
	if (Skeleton)
		Skeleton->Release();
	delete[] Name;
}
