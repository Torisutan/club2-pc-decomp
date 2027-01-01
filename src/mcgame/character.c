// The file name is in the exe, and #line gives an allocation its original line number. The names of the functions are ours.
#include "mcgame/cardriver.h"
#include "core/new.h"
#include "core/output.h"
#include "cranimation/animation.h"
#include "cranimation/frame.h"
#include "cranimation/ragdoll.h"
#include "cranimation/ragdollmgr.h"
#include "cranimation/ragdolltype.h"
#include "cranimation/skeldata.h"
#include "cranimation/skeleton.h"
#include "data/resource.h"
#include "data/string.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcsoundfx.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/carsim.h"
#include "mcgame/mcdata.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/level.h"

#include <malloc.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int FramesPerPose = 3;                            // 0x006629F4, our name. The animations have 10 poses a second.

// 0x004D7FF0
void mcRider::Play(crAnimation *animation, int mode)
{
	Animation = animation;
	if (mode == PLAY_BACKWARD)
		Frame = Animation->FrameCount - 1;
	else
		Frame = 0;
	FrameStep = 0;
	PlayMode = mode;
}

// 0x004D8040
void mcRider::SetAction(int action, int mode)
{
	Action = action;
	if (Action == NONE)
		Play(0, PLAY_ONCE);
	else
		Play(Animations[Action], mode);
}

// 0x004D8080
bool mcRider::MirrorSteering(crAnimFrame &frame, int steer, int nextSteer)
{
	if (Lean < 0.0f && steer != STEER_LOOK_LEFT && nextSteer != STEER_LOOK_LEFT && steer != STEER_LOOK_RIGHT && nextSteer != STEER_LOOK_RIGHT
		&& steer != STEER_LEFT && nextSteer != STEER_LEFT && steer != STEER_RIGHT && nextSteer != STEER_RIGHT
		&& steer != STEER_REVERSE && nextSteer != STEER_REVERSE) {
		frame.Mirror(SkeletonData);
		return true;
	}
	if (steer == STEER_LOOK_LEFT || steer == STEER_LEFT) {
		frame.Mirror(SkeletonData);
		return true;
	}
	return false;
}

// 0x004D8110
bool mcRider::MirrorAction(crAnimFrame &frame)
{
	if (Action == IDLE_TURN_LEFT || Action == IMPACT_ARM_LEFT || Action == FLY_LEFT || Action == IMPACT_LEFT || Action == FINISH_LEFT) {
		frame.Mirror(SkeletonData);
		return true;
	}
	return false;
}

// 0x004D8150
bool mcRider::Virtual30(phImpact *impact, phInst *other)
{
	if (Ragdoll && Animation) {
		if (PHLEVEL->States[other->LevelIndex] == phLevel::STATE_FIXED) {
			// The average of the normals, or the first one if they point against each other.
			const Vector3 &first = impact->Contacts[0].Normal;
			Vector3 normal = first;
			int i;
			for (i = 1; i < impact->NumContacts; i++)
				normal.Add(impact->Contacts[i].Normal);
			if (i > 1) {
				float mag = normal.Mag();
				if (mag > 0.001f)
					normal.Scale(1.0f / mag);
				else
					normal = first;
			}
			Up.Negate(normal);
			if (Action == CRASH_FLYING || Action == FLY_OVER || Action == FLY_FRONT || Action == FLY_BACK || Action == FLY_LEFT || Action == FLY_RIGHT) {
				if (Action == FLY_OVER)
					SetAction(IMPACT_OVER, PLAY_HOLD);
				else if (Action == FLY_FRONT)
					SetAction(IMPACT_FRONT, PLAY_HOLD);
				else if (Action == FLY_BACK)
					SetAction(IMPACT_BACK, PLAY_HOLD);
				else if (Action == FLY_LEFT)
					SetAction(IMPACT_LEFT, PLAY_HOLD);
				else if (Action == FLY_RIGHT)
					SetAction(IMPACT_RIGHT, PLAY_HOLD);
				else
					SetAction(CRASH_CRINGE, PLAY_ONCE);
				WipeoutSound->Play(AUDIOMGR->CarImpactGroup);
				return true;
			}
		}
	} else if (!Animation && CarSim->Mode == vehCarSim::MODE_DRIVE) {
		Vector3 impulse(impact->GetTotalImpulse(CarSim->GetInst()));
		float mag = impulse.Length();
		if (mag < 500.0f)
			return false;
		if (CarSim->Speed < 5.0f)
			return false;
		const phInst *inst = CarSim->GetInst();
		float side = impulse.Dot(inst->Matrix.a);
		if (mag > 700.0f) {
			if (impulse.Dot(inst->Matrix.c) > 560.0f) {
				if (Steer != STEER_FORWARD && NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_FORWARD;
					BlendRate = 6.0f;
				}
			} else if (side > 70.0f) {
				if (NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_LEFT;
					BlendRate = 4.0f;
				}
			} else if (side < -70.0f) {
				if (NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_RIGHT;
					BlendRate = 4.0f;
				}
			} else {
				if (NextSteer != STEER_SLOW && NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_SLOW;
					BlendRate = 4.0f;
				}
			}
		}
		if (other && (other->GetArchetype()->TypeFlags & 0x200)) {
			if (fabsf(side) > 350.0f)
				SetAction(IMPACT_LEG_FLAIL, PLAY_ONCE);
			else if (side > 70.0f)
				SetAction(IMPACT_ARM_LEFT, PLAY_ONCE);
			else if (side < -70.0f)
				SetAction(IMPACT_ARM_RIGHT, PLAY_ONCE);
		}
	}
	return true;
}

// 0x004D8530
void mcRider::FreeRagdoll()
{
	if (Ragdoll) {
		Ragdoll->Deactivate(Skeleton, true);
		Ragdoll->SetInst(0);
		Ragdoll = 0;
		Skeleton->Root = &DriverMatrix;
		BodyMatrix = &CarSim->GetMatrix();
	}
}

// 0x004D8590
void mcRider::Virtual2C(const Vector3 *impulse)
{
	if (Ragdoll)
		return;
	if (impulse) {
		const phInst *inst = CarSim->GetInst();
		float ahead = impulse->InvMag() * impulse->Dot(inst->Matrix.c);
		if (ahead > 0.6f) {
			if (CarSim->Speed > 40.0f)
				SetAction(EJECT_OVER, PLAY_ONCE);
			else
				SetAction(EJECT_FRONT, PLAY_ONCE);
		} else if (ahead < -0.45f) {
			SetAction(EJECT_BACK, PLAY_ONCE);
		} else if (impulse->Dot(inst->Matrix.a) > 0.0f) {
			SetAction(EJECT_RIGHT, PLAY_ONCE);
		} else {
			SetAction(EJECT_LEFT, PLAY_ONCE);
		}
	} else {
		const phInst *inst = CarSim->GetInst();
		if (inst->Matrix.c.y > 0.79f)
			SetAction(EJECT_OVER, PLAY_ONCE);
		else if (inst->Matrix.c.y < -0.79f)
			SetAction(EJECT_BACK, PLAY_ONCE);
		else if (inst->Matrix.a.y > 0.79f)
			SetAction(EJECT_RIGHT, PLAY_ONCE);
		else if (inst->Matrix.a.y < -0.79f)
			SetAction(EJECT_LEFT, PLAY_ONCE);
		else
			SetAction(EJECT_BACK, PLAY_ONCE);
	}
}

// 0x004D8710
mcRiderInst::mcRiderInst()
{
	Rider = 0;
}

// 0x004D8730
int mcRiderInst::GetType() const
{
	return 9;
}

// 0x004D8740
mcRiderInst::~mcRiderInst()
{
}

// 0x004D8750
bool mcRiderInst::Virtual18(phImpact *impact, phInst *other)
{
	return Rider->Virtual30(impact, other);
}

// 0x004D8760
void mcRider::SetTexture(gfxModel *model, int paint)
{
	if (!model)
		return;
	gfxShader **shaders = model->Shaders;
	for (int i = 0; i < model->ShaderCount; i++) {
		if (shaders[i]->Texture0)
			shaders[i]->Texture0 = Paints[paint];
	}
}

// 0x004D87A0
void mcRider::SetOwnTexture(gfxModel *model)
{
	if (!model)
		return;
	gfxShader **shaders = model->Shaders;
	for (int i = 0; i < model->ShaderCount; i++) {
		if (shaders[i]->Texture0)
			shaders[i]->Texture0 = OwnTexture;
	}
}

// 0x004D8A00
void mcRider::Reset()
{
	vehDriver::Reset();
	FreeRagdoll();
	SetAction(NONE, PLAY_ONCE);
	IdleTime = 0.0f;
	Unknown238 = true;
	Steer = STEER_STOP;
	NextSteer = NONE;
	Lean = 0.0f;
	Blend = 0.0f;
	LeanRate = 5.0f;
	Unknown250 = 0;
	Unknown254 = 0;
	Up.Set(0.0f, 1.0f, 0.0f);
	if (!(Flags & FLAG_ACTIVE) && Animations[RESET])
		SetAction(RESET, PLAY_ONCE);
}

// 0x004D8A90
void mcRider::InitRagdoll(const char *type)
{
	RagdollType = RAGDOLLMGR->GetType(type, SkeletonData);
	if (RagdollType) {
		char buffer[64];
		formatf(buffer, sizeof(buffer), "%s_stand", type);
		crAnimation *stand = crAnimation::Create(buffer, true);
		if (stand) {
			crSkeleton skeleton(33, false);
			skeleton.Init(*SkeletonData, 0);
			stand->Frames[0].Pose(skeleton, true);
			skeleton.Update();
			RagdollType->FUN_0057ee00(skeleton);
			const Vector3 &angInertia = RagdollType->Archetype->GetAngInertia();
			if (angInertia.x == 0.0f && angInertia.y == 0.0f && angInertia.z == 0.0f) {
				phArchetypePhys *archetype = (phArchetypePhys *)RagdollType->Archetype;
				archetype->SetAngInertia(archetype->Bound->ComputeAngInertia(archetype->Mass));
			}
			Material.SetElasticity(0.05f);
			Material.SetFriction(0.5f);
			RagdollType->Archetype->GetBound()->SetMaterial(&Material);
			stand->Release();
		} else {
			RagdollType = 0;
			Warningf("Couldn't find the stand animation file %s_stand.anim", type);
		}
	}
}

// 0x004D8C10
void mcRider::ActivateRagdoll()
{
	if (!RagdollType || Ragdoll)
		return;
	Ragdoll = RAGDOLLMGR->GetFree(RagdollType);
	if (!Ragdoll)
		return;
	Matrix34 matrix;
	matrix.Set3x3(CarSim->GetMatrix());
	matrix.d.Set(RagdollType->RootMatrix.d);
	matrix.d.Dot(Skeleton->Globals[RagdollType->RootBone]);
	phIntersection intersection;
	if (PHLEVEL->TestSphere(matrix.d, 1.0f, &intersection, Inst, 0x11))
		matrix.d.AddScaled(intersection.Normal, intersection.Depth);
	Inst->SetMatrix(matrix);
	Ragdoll->InertialCS->Unknown1EC = false;
	Ragdoll->Activate(Skeleton, Inst, true);
	phInst *inst = Ragdoll->Inst;
	Matrix34 &instMatrix = inst->Matrix;
	if (instMatrix.a.IsNonZero() && instMatrix.b.IsNonZero() && instMatrix.c.IsNonZero()) {
		instMatrix.b.Normalize();
		instMatrix.c.Cross(instMatrix.a, instMatrix.b);
		instMatrix.c.Normalize();
		instMatrix.a.Cross(instMatrix.b, instMatrix.c);
	} else {
		instMatrix.Identity3x3();
	}
	inst->SetArchetype(Ragdoll->Archetype);

	// He goes on as in the animation.
	Vector3 last = Animation->Frames[Animation->FrameCount - 1].GetVector(0);
	Vector3 first = Animation->Frames[0].GetVector(0);
	Vector3 move;
	move.Subtract(last, first);
	move.Scale(30.0f / Animation->FrameCount / FramesPerPose);
	move.Dot3x3(CarSim->GetMatrix());
	Vector3 velocity;
	if (CarSim->GetICS())
		CarSim->GetICS()->GetLocalVelocity(inst->Matrix.d, velocity, 0);
	else
		velocity.Zero();
	velocity.Add(move);
	velocity.Scale(Ragdoll->Collider.InertialCS->GetMass());
	Ragdoll->Collider.AddImpulse(velocity);
	BodyMatrix = Ragdoll->Collider.Matrix;
	Up.Set(0.0f, 1.0f, 0.0f);
}

// 0x004D8F60
void mcRider::SetPaint(int paint)
{
	if (NumPaints) {
		CurrentTexture = Paints[paint];
		if (CurrentTexture)
			SetTexture(Model, paint);
	}
}

// 0x004D8F90
void mcRider::RestoreTexture()
{
	CurrentTexture = OwnTexture;
	if (OwnTexture)
		SetOwnTexture(Model);
}

// 0x004D8FB0
mcRider::mcRider()
{
	int i;
	CarSim = 0;
	Input = 0;
	SkeletonData = 0;
	Skeleton = 0;
	Model = 0;
	Unknown1D0 = 0;
	Unknown0EC = 0;
	for (i = 0; i < NUM_STEER; i++)
		SteerAnimations[i] = 0;
	for (i = 0; i < NUM_ACTIONS; i++)
		Animations[i] = 0;
	Action = NONE;
	Animation = 0;
	Ragdoll = 0;
	RagdollType = 0;
	WipeoutSound = 0;
	Inst = 0;
	BlendRate = 1.0f;
	Filter = 0.0f;
	for (i = 0; i < MaxPaints; i++)
		Paints[i] = 0;
	CurrentTexture = 0;
	PlayerTexture = 0;
	OwnTexture = 0;
	NumPaints = 0;
	Paint = 0;
	Reset();
	FramesPerPose = gfxPipeline::FrameInterval == 1 ? 6 : 3;
}

// 0x004D90C0
mcRider::~mcRider()
{
	int i;
	RestoreTexture();
	for (i = 0; i < NUM_STEER; i++) {
		if (SteerAnimations[i])
			SteerAnimations[i]->Release();
	}
	for (i = 0; i < NUM_ACTIONS; i++) {
		if (Animations[i])
			Animations[i]->Release();
	}
	FreeRagdoll();
	if (RagdollType)
		RAGDOLLMGR->ReleaseType(RagdollType);
	delete WipeoutSound;
	delete Inst;
	if (SkeletonData)
		SkeletonData->Release();
	delete Skeleton;
	for (i = 0; i < NumPaints; i++) {
		if (i == 0)
			delete TextureName;
		if (Paints[i])
			gfxReleaseTexture(Paints[i]);
	}
	if (PlayerTexture)
		gfxReleaseTexture(PlayerTexture);
	gfxReleaseModel(Model);
}

// 0x004D9220
void mcRider::Init(vehCarSim *carSim, vehInput *input, const char *name, const char *type, const char *character, bool isPlayer)
{
	vehDriver::Init(carSim, name);
	CarSim = carSim;
	Input = input;
	if (type) {
		char buffer[32];
		formatf(buffer, sizeof(buffer), "%s_h", type);
		Model = gfxGetModel(buffer, 0, 0x112);
	}
	LoadPaints(Model, name, isPlayer);
	if (!Model)
		return;
	char buffer[32];
#line 195
	Inst = NEW mcRiderInst;
	Inst->Rider = this;
	SkeletonData = crSkeletonData::Create("anim", type);
#line 205
	Skeleton = NEW crSkeleton(33, false);
	Skeleton->Init(*SkeletonData, &DriverMatrix);
	formatf(buffer, sizeof(buffer), "%s_steer_stop", type);
	SteerAnimations[STEER_STOP] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_slow", type);
	SteerAnimations[STEER_SLOW] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_med", type);
	SteerAnimations[STEER_MED] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_fast", type);
	SteerAnimations[STEER_FAST] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_duck", type);
	SteerAnimations[STEER_DUCK] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_brake", type);
	SteerAnimations[STEER_BRAKE] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_wheelie", type);
	SteerAnimations[STEER_WHEELIE] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_burnout", type);
	SteerAnimations[STEER_BURNOUT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_lookright", type);
	SteerAnimations[STEER_LOOK_RIGHT] = crAnimation::Create(buffer, false);
	SteerAnimations[STEER_LOOK_LEFT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_reverse", type);
	SteerAnimations[STEER_REVERSE] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_forward", type);
	SteerAnimations[STEER_FORWARD] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_right", type);
	SteerAnimations[STEER_RIGHT] = crAnimation::Create(buffer, false);
	SteerAnimations[STEER_LEFT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_steer_brake", type);
	SteerAnimations[STEER_AIR_BRAKE] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_air_roll", type);
	SteerAnimations[STEER_AIR_ROLL] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_reverse", type);
	Animations[REVERSE] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_idle_leanback", type);
	Animations[IDLE_LEAN_BACK] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_idle_turnright", type);
	Animations[IDLE_TURN_RIGHT] = crAnimation::Create(buffer, false);
	Animations[IDLE_TURN_LEFT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_idle_flipoff", type);
	Animations[IDLE_FLIP_OFF] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_reset", type);
	Animations[RESET] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_shift", type);
	Animations[SHIFT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_brake", type);
	Animations[BRAKE] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_handbrake", type);
	Animations[HANDBRAKE] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_impact_armright", type);
	Animations[IMPACT_ARM_RIGHT] = crAnimation::Create(buffer, false);
	Animations[IMPACT_ARM_LEFT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_impact_legflail", type);
	Animations[IMPACT_LEG_FLAIL] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_eject_over", type);
	Animations[EJECT_OVER] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_eject_front", type);
	Animations[EJECT_FRONT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_eject_back", type);
	Animations[EJECT_BACK] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_eject_right", type);
	Animations[EJECT_RIGHT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_eject_left", type);
	Animations[EJECT_LEFT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_fly_over", type);
	Animations[FLY_OVER] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_fly_front", type);
	Animations[FLY_FRONT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_fly_back", type);
	Animations[FLY_BACK] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_fly_right", type);
	Animations[FLY_RIGHT] = crAnimation::Create(buffer, false);
	Animations[FLY_LEFT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_impact_over", type);
	Animations[IMPACT_OVER] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_impact_front", type);
	Animations[IMPACT_FRONT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_impact_back", type);
	Animations[IMPACT_BACK] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_impact_right", type);
	Animations[IMPACT_RIGHT] = crAnimation::Create(buffer, false);
	Animations[IMPACT_LEFT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_finish_over", type);
	Animations[FINISH_OVER] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_finish_front", type);
	Animations[FINISH_FRONT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_finish_back", type);
	Animations[FINISH_BACK] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_finish_right", type);
	Animations[FINISH_RIGHT] = crAnimation::Create(buffer, false);
	Animations[FINISH_LEFT] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_crash_flying", type);
	Animations[CRASH_FLYING] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_crash_twitch", type);
	Animations[CRASH_TWITCH] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_crash_cringe", type);
	Animations[CRASH_CRINGE] = crAnimation::Create(buffer, false);
	formatf(buffer, sizeof(buffer), "%s_crash_situp", type);
	Animations[CRASH_SIT_UP] = crAnimation::Create(buffer, false);
#line 368
	WipeoutSound = NEW mcSoundFx;
	WipeoutSound->Init(3, 0);
	WipeoutSound->AddSound("wipeout:wipeout_01");
	WipeoutSound->AddSound("wipeout:wipeout_02");
	WipeoutSound->AddSound("wipeout:wipeout_03");
	WipeoutSound->SetVolume(1.0f);
	Flags &= ~FLAG_ACTIVE;
	InitRagdoll(type);
}

// 0x004DB7E0
void mcRider::Virtual28(int)
{
	SetPaint(Paint);
	if (Model && !(Flags & FLAG_ACTIVE)) {
		Matrix44 *matrices = (Matrix44 *)_alloca(Skeleton->Data->BoneCount * sizeof(Matrix44));
		gfxRenderState::SetWorld(gfxIdentity);
		Skeleton->Attach(matrices);
		Model->Draw(matrices, Model->Shaders, 0);
	}
}
