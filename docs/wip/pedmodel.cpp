// The functions of src/mcped/pedmodel.cpp that do not match yet.
#include "mcped/pedmodel.h"

#include <math.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "cranimation/animation.h"
#include "cranimation/frame.h"
#include "cranimation/ragdollmgr.h"
#include "cranimation/ragdolltype.h"
#include "cranimation/skeldata.h"
#include "data/asset.h"
#include "data/random.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "gfx/light.h"
#include "gfx/model.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcbanger/archetype.h"
#include "mcgame/mcdata.h"
#include "mcgame/racestate.h"
#include "mclevel/level.h"
#include "mcped/ped.h"
#include "ph/bound.h"
#include "snd_control/control3d.h"

// #line gives an allocation its original line number, which the exe holds.

// From here on a person has the second and the third model.
extern float Unknown006C39A0;
extern float Unknown006C39A4;

int FindPedAnimation(const char *name);                  // 0x00542920

// The exe has an "add eax, 0x10" (the address of the animator) before the call of floor that has no effect. 8 variants.
// Another with the animator named: no change.
// Round 9: 1 variant: no change.
// 0x00541C50
int mcPedModel::GetFrame() const
{
	return Ped->Animator.GetFrame();
}

// Four instructions use other registers, all from the call of GetType on. 8 variants.
// Another 4 (type of Data named, without manager): no better.
// 0x00541C80
void mcPedModelType::Load(const char *folder, const char *name, const char *extension)
{
	if (CurrentRace.UseResources)
		Data = (mcPedModelData *)FUN_00614ef0(name, MAKE_MAGIC('P', 'E', 'D', '0'));
	else
		Data = 0;
	if (!Data) {
#line 500 "pedmodel.cpp"
		Data = NEW mcPedModelData;
		Stream *stream = ASSETP->Open(folder, name, extension, false, true);
		if (!stream) {
			Errorf("could not load ped: %s/%s.%s", folder, name, extension);
			return;
		}
		datTokenizer tokenizer(name, stream);
		char token[256];
		tokenizer.GetToken(token, sizeof(token));
		while (token[0]) {
			if (strcmp(token, "skel:") == 0) {
				tokenizer.GetToken(token, sizeof(token));
				Data->Skeleton = crSkeletonData::Create(token);
			} else if (strcmp(token, "lod") == 0) {
				int lod = tokenizer.GetInt();
				tokenizer.MatchToken("{");
				tokenizer.GetToken(token, sizeof(token));
				Data->Lods[lod] = gfxGetModel(token, 0, 0);
				tokenizer.MatchToken("}");
			} else if (strcmp(token, "anim") == 0) {
				tokenizer.MatchToken("{");
				tokenizer.GetToken(token, sizeof(token));
				while (strcmp(token, "}") != 0) {
					int animation = FindPedAnimation(token);
					tokenizer.GetToken(token, sizeof(token));
					if (animation != -1)
						Data->Animations[animation] = crAnimation::Create(token, false);
					tokenizer.GetToken(token, sizeof(token));
				}
			} else if (strcmp(token, "phys:") == 0) {
				tokenizer.GetToken(token, sizeof(token));
				Data->SetArchetype(mcArchetypeBreak::Get(token));
			}
			tokenizer.GetToken(token, sizeof(token));
		}
		stream->Close();
	}

	phArchetype *archetype = Data->Archetype;
	if (archetype) {
		archetype->SetTypeFlags(0x2000, true);
		archetype->SetTypeFlags(0x8000, true);
		archetype->IncludeFlags = 0x12;
		archetype->SetIncludeFlags(0x4000, true);
	}

	crRagdollMgr *manager = RAGDOLLMGR;
	crRagdollType *ragdoll = manager->GetType("ped", Data->Skeleton);
	if (ragdoll) {
		crAnimation *stand = Data->Animations[0];
		if (stand) {
			crSkeleton skeleton(100, false);
			skeleton.Init(*Data->Skeleton, 0);
			stand->Frames[0].Pose(skeleton, false);
			skeleton.Update();
			ragdoll->FUN_0057ee00(skeleton);
			if (ragdoll->Archetype->GetAngInertia().IsZero())
				((phArchetypePhys *)ragdoll->Archetype)->CalcAngInertia();
			ragdoll->Archetype->SetTypeFlags(0x2000, true);
			ragdoll->Archetype->SetTypeFlags(0x8000, true);
			ragdoll->Archetype->IncludeFlags = 0x1B;
			ragdoll->Archetype->SetIncludeFlags(0x4000, true);
			Data->Ragdoll = ragdoll;
		} else {
			Warningf("Couldn't find the stand animation file %s.ped", name);
		}
	}

#line 629 "pedmodel.cpp"
	ImpactSound = NEW snd3DControl("impacts:ped");
	ImpactSound->SetGroup(AUDIOMGR->ImpactGroup);
	Texture = Data->Lods[0]->Shaders[0]->Texture0;
}

// The exe keeps color.w on the stack after the multiplications and reads color.y again, here it is the other way round. 9 variants.
// Another 3 (color initialized with the light, Scale with two arguments): 44 or more.
// 0x00542600
void mcPedModel::Draw(int pass)
{
	if (IsInView()) {
		float distance = Matrix.d.Dist((const Vector3 &)gfxRenderState::GetCamera().d);
		if (distance < Unknown006C39A4)
			Lod = 0;
		else if (distance < Unknown006C39A0)
			Lod = 1;
		else
			Lod = 2;
		Vector4 color;
		color = LEVEL->GetLight(Matrix.d, 1.4f, 3 - Lod);
		color.Scale(1.3f);
		if (color.x > 1.0f)
			color.x = 1.0f;
		if (color.y > 1.0f)
			color.y = 1.0f;
		if (color.z > 1.0f)
			color.z = 1.0f;
		if (color.w > 1.0f)
			color.w = 1.0f;
		gfxLight light;
		light.Diffuse = color;
		light.Direction.Set(0.0f, -0.99f, 0.0f);
		gfxRenderState::SetLight(0, &light);
		GetType()->Draw(this, pass);
	}
	SwapBuffers();
}
