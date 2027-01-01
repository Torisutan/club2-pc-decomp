// The file name is in the exe, next to its allocations. #line gives an allocation its original line number.
#include "mcbanger/banger.h"
#include "core/new.h"
#include "core/output.h"
#include "cranimation/animation.h"
#include "cranimation/blender.h"
#include "cranimation/skeldata.h"
#include "cranimation/skeleton.h"
#include "data/hash.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "mcai/trafficlight.h"
#include "mcaudio/impactsound.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcbanger/archetype.h"
#include "mcbanger/hingecollider.h"
#include "mceffects/glass.h"
#include "mceffects/mceffects.h"
#include "mcgame/car.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mclevel/level.h"
#include "ph/bound.h"
#include "ph/boundsphere.h"
#include "ph/impact.h"
#include "ph/level.h"
#include "ph/sleep.h"
#include "swptx/system.h"
#include "vector/mathutil.h"
#include "vector/pack.h"
#include "vector/transformpoint.h"
#include <float.h>
#include <math.h>
#include <string.h>

// The largest distance at which a banger that is put back would be seen.
float Unknown00662800 = 150.0f;

HashTable mcBangerBirthRule::Table(101);

// The angle for a part of a turn, from 0 to 1.
static inline float GetAngle(float turn)
{
	turn *= 2.0f * PI;
	return -(turn - PI);
}

// The opposite of FUN_0060d500.
// 0x00473EA0
void FUN_00473ea0(Vector3 &angles, unsigned int packed)
{
	angles.x = GetAngle((packed & 0x7ff) / 2048.0f);
	angles.y = GetAngle((packed >> 11 & 0x7ff) / 2048.0f);
	angles.z = GetAngle((packed >> 22) / 1024.0f);
}

// 0x00473F90
mcBangerModel::mcBangerModel()
{
	Type = 0;
}

// 0x00473FB0
mcBangerModel::~mcBangerModel()
{
	if (Type)
		Type->RefCount--;
}

// 0x00473FC0
void mcBangerModel::Init(const char *city, mcBangerType *type, const char *name)
{
	Type = type;
	Type->RefCount++;
	Prop.Init(city, Type->Name);

	const char *farNames[] = {
		"l_prop_flashing_light_red_x",
		"l_prop_light_red_x",
		"p_prop_flashing_light_red_x",
		"p_prop_light_red_x",
		"t_prop_flashing_light_red_x",
		"t_prop_light_red_x",
	};
	for (int i = 0; i < 6; i++) {
		if (strcmp(name, farNames[i]) == 0) {
			Prop.Flags |= mcPropModel::FLAG_FAR;
			break;
		}
	}
	Prop.SetFlag(mcPropModel::FLAG_ANIM_TEXTURE, strncmp(name + 7, "animtextureu", 12) == 0);
	Prop.SetFlag(mcPropModel::FLAG_FLASHING, strncmp(name + 7, "flashing", 8) == 0);
}

// 0x004740C0
mcBangerGfx::mcBangerGfx()
{
}

// 0x004740D0
mcBangerGfx::~mcBangerGfx()
{
	Model.Prop.SetVisible(false);
}

// 0x004740F0
void mcBangerGfx::Init(const char *name, mcBangerType *type)
{
	Model.Init(LEVEL->PropFolder, type, name);
}

// 0x00474110
void mcBangerGfx::Reset()
{
	Model.Prop.SetMatrix(&Matrix, Model.Type->Far);
	Model.Prop.SetVisible(true);
}

// 0x00474140
void mcBangerGfx::InitLights()
{
	Model.Prop.InitLights();
}

// 0x00474150
mcBangerFixed::mcBangerFixed()
{
	Size = 1.0f;
}

// 0x00476240
mcBangerFixed::~mcBangerFixed()
{
	Remove();
}

// 0x00474320
void mcBangerFixed::Reset()
{
	Model.Prop.SetMatrix(&Matrix, Model.Type->Far);
	Model.Prop.SetVisible(true);
	if (Model.Type->Obstacle) {
		RAILNETWORK->Obstacles->Remove(this);
		RAILNETWORK->Obstacles->Update(this);
	}
}

// 0x00474380
void mcBangerFixed::Remove()
{
	Model.Prop.SetVisible(false);
	if (LevelIndex != NoLevelIndex)
		PHLEVEL->DeleteObject(LevelIndex);
	if (Model.Type->Obstacle)
		RAILNETWORK->Obstacles->Remove(this);
}

// 0x004743D0
void mcBangerFixed::InitLights()
{
	Model.Prop.InitLights();
}

// 0x004743E0
const Matrix34 &mcBangerFixed::GetObstacleMatrix()
{
	return Matrix;
}

// 0x004743F0
const Vector3 &mcBangerFixed::GetVelocity()
{
	return ORIGIN;
}

// 0x00474400
float mcBangerFixed::GetSize(Vector2 &size)
{
	size.Set(Size, Size);
	return Size;
}

// 0x00474420
void mcBanger::InitLights()
{
	Model.Prop.InitLights();
	for (int i = 0; i < Unknown0E; i++)
		Parts[i].Prop.InitLights();
}

// 0x00474460
bool mcBanger::IsPlayerNear(float distance2) const
{
	bool isNear = false;
	int count = CurrentRace.NumPlayers;
	for (int i = 0; i < count; i++) {
		if (CurrentRace.Players[i].View != -1 && PLAYERMGR->IsValid(i)) {
			const Vector3 &position = PLAYERMGR->GetPlayer(i)->GetCar()->GetPosition();
			float x = position.x - Matrix.d.x;
			float z = position.z - Matrix.d.z;
			if (x * x + z * z < distance2) {
				isNear = true;
				break;
			}
		}
	}
	return isNear;
}

// 0x00474500
bool mcBanger::CanPutBack() const
{
	float distance2 = Unknown00662800 * Unknown00662800;
	if (Unknown0F & FLAG_BROKEN) {
		if (IsPlayerNear(distance2))
			return false;
		return true;
	}
	return false;
}

// 0x00474530
void mcBanger::Remove(bool delete_)
{
	Model.Prop.SetVisible(false);
	if (delete_)
		PHLEVEL->DeleteInst(this);
	else if (LevelIndex != NoLevelIndex && LevelIndex != StartLevelIndex)
		PHLEVEL->DisableObject(LevelIndex);
	for (int i = 0; i < Unknown0E; i++) {
		Parts[i].Prop.SetVisible(false);
		if (Parts[i].LevelIndex != NoLevelIndex)
			PHLEVEL->DeleteObject(Parts[i].LevelIndex);
	}
	Unknown0F = FLAG_GONE;
}

// 0x004745D0
void mcBanger::GetStartMatrix(Matrix34 &matrix) const
{
	matrix.d.Set(Unknown44, Unknown42 * 0.01f - 200.0f, Unknown48);
	Vector3 angles;
	FUN_00473ea0(angles, Unknown4C);
	matrix.FromEulersZXY(angles);
}

// 0x00474630
float mcBanger::GetTimeSinceBreak() const
{
	return fmodf(datTimeManager::GetElapsedTime() - Unknown0C * (1.0f / 30.0f), 2180.0f);
}

// 0x00474660
void mcBanger::PlayImpactSound(phImpact *impact, phInst *inst)
{
	if (Model.Type->ImpactSound && !Model.Type->ImpactSound->IsPlaying()) {
		float force = impact->GetTotalImpulse(inst).Mag() - 1000.0f;
		if (force > 0.0f) {
			force *= 0.001f;
			if (force > 1.0f)
				force = 1.0f;
			if (!(Model.Type->LockPitch & mcBangerType::LOCK_IMPACT_PITCH))
				Model.Type->ImpactSound->SetFrequency(1.5f - force * 0.5f);
			if (Model.Type->NumParts)
				Model.Type->ImpactSound->StartImpact(Parts[0].Matrix.d, AUDIOMGR->ImpactGroup, false);
			else
				Model.Type->ImpactSound->StartImpact(Matrix.d, AUDIOMGR->ImpactGroup, false);
		}
	}
}

// 0x00474770
void mcBanger::PlayBreakSound(float time)
{
	mcTimedSoundFx *sound = Model.Type->BreakSound;
	if (sound) {
		sound->StartImpact(Matrix.d, AUDIOMGR->ImpactGroup, false);
		sound->SetTimeLeft(time);
	}
}

// 0x004747B0
void mcBangerFixed::PlayBumpSound(float force)
{
	mcImpactSoundFx *sound = Model.Type->BumpSound;
	if (sound && !sound->IsPlaying()) {
		force -= 3000.0f;
		if (force > 0.0f) {
			force *= 0.00025f;
			if (force > 1.0f)
				force = 1.0f;
			if (!(Model.Type->LockPitch & mcBangerType::LOCK_BUMP_PITCH))
				sound->SetFrequency(1.5f - force * 0.5f);
			sound->PlayAt(Matrix.d, AUDIOMGR->ImpactGroup);
		}
	}
}

// 0x00474850
const Matrix34 &mcBanger::GetMatrix() const
{
	static Matrix34 matrix;
	if (Model.Type->Animated) {
		matrix.Set(Matrix);
		return matrix;
	}
	return Matrix;
}

bool Unknown00696858;

// 0x004748E0
bool mcBanger::Virtual14(phImpact *impact, phInst *other)
{
	if (Unknown00696858 && other && other->GetType() != BANGER) {
		if (impact->GetInstA(-1) == other)
			impact->ColliderA = 0;
		else if (impact->InstB == other)
			impact->ColliderB = 0;
	}
	return false;
}

// 0x00475260
float mcBanger::Virtual20() const
{
	if (!Model.Type->Constrained) {
		if (Model.Type->FixedObject)
			return FLT_MAX;
		int type = Archetype->GetType();
		phArchetype *archetype = Archetype;
		if (type == mcArchetypeBreak::ARCHETYPE_BREAK) {
			float speed = ((mcArchetypeBreak *)archetype)->ImpactThreshold;
			return archetype->GetMass() * speed * speed;
		}
		float speed = mcArchetypeBreak::DefaultImpactThreshold;
		return archetype->GetMass() * speed * speed;
	}
	return 0.0f;
}

// 0x004752F0
bool FUN_004752f0(const phBound *bound)
{
	Vector3 size;
	bound->GetSize(size);
	if (size.x > 0.8f && size.y > 0.8f && size.z > 0.8f)
		return true;
	return false;
}

// 0x00475D30
void mcRaceBanger::LoadAnimation(int index, const char *name)
{
	Animations[index] = crAnimation::Create(name, false);
}

// 0x00475D60
mcBangerAnimation::mcBangerAnimation()
{
	Matrices = 0;
	Skeleton = 0;
	Blender = 0;
	Index = 0;
}

// 0x00475D80
void mcBangerAnimation::Init(mcBanger *banger, int index)
{
#line 2103
	Skeleton = NEW crSkeleton(100, false);
	Skeleton->Init(*banger->Model.Type->Skeleton, 0);
#line 2107
	Matrices = NEW Matrix34[banger->Model.Type->Skeleton->BoneCount];
#line 2109
	Blender = NEW crBlender(Skeleton, 1, 0, true);
	Root.Set(banger->Matrix);
	Skeleton->Root = &Root;
	Skeleton->Update();
	Blender->Update();
	Skeleton->Attach(Matrices);
	Index = index;
}

// 0x00475E90
void mcBangerAnimation::Update(mcBanger *banger)
{
	Blender->Update();
	Skeleton->Update();
	Skeleton->Attach(Matrices);
}

// 0x00475EC0
void mcBangerAnimation::Play(crAnimation *animation)
{
	if (animation) {
		if (!Blender->Slots->IsActive()) {
			Blender->Slots->Play(animation);
			Blender->Slots->Loop = false;
		}
	} else {
		Blender->Slots->Stop();
		Blender->Slots->Loop = false;
	}
}

// 0x00475F00
mcBangerPartType::mcBangerPartType()
{
	Name = 0;
	Offset.Zero();
}

// 0x00475F10
void mcBangerPartType::SetName(const char *name)
{
#line 2194
	Name = StringDuplicate(name, __FILE__, __LINE__);
}

// 0x00475F30
mcBangerPart::mcBangerPart()
{
	Offset.Zero();
	Parent = 0;
}

// 0x00475F60
mcBangerPart::~mcBangerPart()
{
}

// 0x00475F80
void mcBangerPart::Activated(phLevel *level)
{
	phCollider *collider = level->GetCollider(LevelIndex);
	phSleep *sleep = collider->Sleep;
	if (sleep && FUN_004752f0(collider->Bound))
		sleep->SetUnknown10(true);
}

// 0x00475FB0
bool mcBangerBirthRule::Release()
{
	if (--RefCount <= 0) {
		Table.Delete(Name);
		delete this;
		return true;
	}
	return false;
}

// 0x00475FF0
mcBangerBirthRule::mcBangerBirthRule()
{
	RefCount = 0;
	SprayAfterBroken = false;
	InheritCollisionVelocity = false;
	ImpactStrengthAffectsSpawnRate = false;
	MinForceToSpawn = 0.0f;
	AlwaysOn = false;
	Emissive = 0.0f;
	InheritMatrix = true;
	RecieveAmbientLighting = true;
	Position.Set(0.0f, 0.0f, 0.0f);
	SpewTimeLimit = 0.0f;
	EmitRate = 1.0f;
}

// 0x00476060
const char *mcBangerBirthRule::GetClassName()
{
	return "ptx";
}

// 0x00476070
mcBangerBirthRule::~mcBangerBirthRule()
{
}

// 0x00476080
mcBangerBirthRule *mcBangerBirthRule::Get(const char *name)
{
	mcBangerBirthRule *rule = (mcBangerBirthRule *)Table.Access(name);
	if (rule == (mcBangerBirthRule *)-1)
		return 0;
	if (rule) {
		rule->RefCount++;
		return rule;
	}
#line 2292
	rule = NEW mcBangerBirthRule;
	rule->SetName(name);
	rule->parFileIO::Load();
	Table.Insert(name, rule);
	rule->RefCount = 1;
	return rule;
}

// 0x00476100
void mcBangerBirthRule::FileIO(datParser &parser)
{
	swPtxBirthRule::FileIO(parser);
	parser.AddValue("m_inheritMatrix", &InheritMatrix);
	parser.AddValue("m_sprayAfterBroken", &SprayAfterBroken);
	parser.AddValue("m_inheritCollisionVelocity", &InheritCollisionVelocity);
	parser.AddValue("m_bRecieveAmbientLighting", &RecieveAmbientLighting);
	parser.AddValue("m_bImpactStrengthAffectsSpawnRate", &ImpactStrengthAffectsSpawnRate);
	parser.AddValue("m_minForceToSpawn", &MinForceToSpawn);
	parser.AddValue("m_alwaysOn", &AlwaysOn);
	parser.AddValue("m_emissive", &Emissive);
	parser.AddValue("m_position", &Position);
	parser.AddValue("m_spewTimeLimit", &SpewTimeLimit);
	parser.AddValue("m_emitRate", &EmitRate);
}

// 0x00476270
mcBanger::mcBanger()
{
	Parts = 0;
	Unknown0E = 0;
	Unknown0F = 0;
	Unknown0C = 0;
	Unknown44 = 0.0f;
	Unknown48 = 0.0f;
	Unknown4C = 0;
	Animation = 0;
	Unknown42 = 20000;
}

// 0x004762B0
void mcBanger::Init(const char *name, mcBangerType *type)
{
	Model.Init(LEVEL->PropFolder, type, name);
	if (!Model.Type->Animated) {
		Unknown0E = type->NumParts;
		if (Unknown0E) {
#line 385
			Parts = NEW mcBangerPart[Unknown0E];
			for (int i = 0; i < Unknown0E; i++) {
				Parts[i].Prop.InitPart(LEVEL->PropFolder, type->Parts[i]->GetName());
				Parts[i].Offset = type->Parts[i]->GetOffset();
				Parts[i].Matrix.Set(Matrix);
				Vector3 position;
				TransformPoint(position, Parts[i].Offset, Parts[i].Matrix);
				Parts[i].Matrix.d.Set(position);
				Parts[i].Prop.SetMatrix(&Parts[i].Matrix, false);
				phArchetype *archetype = mcArchetypeBreak::Get(type->Parts[i]->GetName());
				if (!archetype) {
#line 404
					archetype = NEW phArchetypePhys;
					archetype->SetBound(NEW phBoundSphere(1.0f));
					archetype->SetMass(10.0f);
					archetype->SetAngInertia(Vector3(10.0f, 10.0f, 10.0f));
					Errorf("Can't find bound file: %s", type->Parts[i]->GetName());
				}
				archetype->SetTypeFlags(0x200, true);
				archetype->SetTypeFlags(0x8000, true);
				archetype->SetIncludeFlags(4, false);
				archetype->SetIncludeFlags(0x4000, true);
				Parts[i].SetArchetype(archetype);
			}
		}
	} else {
#line 429
		Animation = NEW mcBangerAnimation;
		Animation->Init(this, Model.Type->RefCount);
		Matrix.Set(*Animation->Matrices);
	}

	if (Model.GetType()->HasEffect(mcBangerType::GLASS))
		GLASSMGR->Add(this);

	Matrix34 matrix;
	matrix.Set(Matrix);
	Unknown44 = matrix.d.x;
	Unknown42 = (unsigned short)((matrix.d.y + 200.0f) * 100.0f);
	Unknown48 = matrix.d.z;
	Vector3 angles;
	angles = matrix.GetEulers("zxy");
	Unknown4C = FUN_0060d500(angles);

	SetArchetype(mcArchetypeBreak::Get(Model.GetName()));
	if (!Archetype) {
		Errorf("mcBanger::Init(): Archetype %s not found", Model.GetName());
		return;
	}
	if (!Archetype->Bound) {
		Errorf("mcBanger::Init(): Archetype %s bound is null", Model.GetName());
		return;
	}
	Archetype->SetTypeFlags(0x200, true);
	if (!Model.GetType()->HasEffect(mcBangerType::EXPLOSION))
		Archetype->SetTypeFlags(0x8000, true);
	Archetype->SetIncludeFlags(4, false);
	Archetype->SetIncludeFlags(0x4000, true);
	PHLEVEL->AddStaticObject(this, false);

	char trafficLight[] = "_prop_trafficlight";
	char stopSign[] = "_prop_sign_stop";
	if (!strncmp(Model.GetName() + 1, trafficLight, strlen(trafficLight))
		|| !strncmp(Model.GetName() + 1, stopSign, strlen(stopSign)))
	{
		aiTrafficLight *light = aiTrafficLightMgr::GetInstance()->FindNearest(Matrix.d);
		light->SetAssociatedBanger(this);
	}
}

// 0x00477610
void mcRaceBanger::PlayAnimation(int index)
{
	if (Animation) {
		if (index < 0)
			Animation->Play(0);
		else if (index == 0)
			Animation->Play(Model.Type->Animation);
		else if (Animations[index - 1])
			Animation->Play(Animations[index]);
		else
			Animation->Play(0);
	}
}

// 0x00477660
mcBangerAnimation::~mcBangerAnimation()
{
	delete[] Matrices;
	delete Skeleton;
	delete Blender;
}

// 0x004776A0
void mcBangerAnimation::Reset(mcBanger *banger)
{
	Blender->Reset();
	if (banger->Model.Type->Animation) {
		Blender->Slots->Play(banger->Model.Type->Animation);
		Blender->Slots->Loop = true;
		Blender->Slots->SetSpeed(banger->Model.Type->AnimSpeed);
		int count = banger->Model.Type->RefCount;
		Blender->Slots->SetPhase((float)(Index % count) / count);
		Update(banger);
	}
}

// 0x00477740
bool mcBanger::UpdatePart(const mcBangerPart *part)
{
	if (Parts == part) {
		Update(true);
		return true;
	}
	return false;
}

// 0x004778D0
mcBanger::~mcBanger()
{
	Remove(true);
	delete[] Parts;
	delete Animation;
}

// 0x00477930
mcRaceBanger::mcRaceBanger()
{
	memset(Animations, 0, sizeof(Animations));
}

// 0x00477960
mcRaceBanger::~mcRaceBanger()
{
}

// LINK merged what follows with functions of other files.
// 0x0055B790
mcBangerPartType::~mcBangerPartType()
{
	delete[] Name;
}

// 0x00475F80
void mcBanger::Activated(phLevel *level)
{
	phCollider *collider = level->GetCollider(LevelIndex);
	phSleep *sleep = collider->Sleep;
	if (sleep && FUN_004752f0(collider->Bound))
		sleep->SetUnknown10(true);
}
