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
#include "mcbanger/bangermgr.h"
#include "mcbanger/forcefield.h"

static int ScaleParticleCount(int count);

// Only the order of the two products under the first square root differs.
// Round 11 (3 variants): the sum or the width in a local: the same 10 lines; z first: 16.
// 0x00474190
void mcBangerFixed::Init(const char *name, mcBangerType *type)
{
	Model.Init(LEVEL->PropFolder, type, name);
	SetArchetype(mcArchetypeBreak::Get(Model.GetType()->Name));
	if (!Archetype) {
		Errorf("mcBangerFixed:Init(): Archetype %s not found!", Model.GetType()->Name);
		return;
	}
	if (!Archetype->Bound) {
		Errorf("mcBangerFixed:Init(): Archetype %s bound is not found!", Model.GetType()->Name);
		return;
	}

	Vector3 size;
	Archetype->Bound->GetSize(size);
	Archetype->SetTypeFlags(0x1000, true);
	if (sqrtf(size.x * size.x + size.z * size.z) > 1.0f)
		Archetype->SetTypeFlags(0x10000, true);
	else
		Archetype->SetTypeFlags(0x10000, false);
	PHLEVEL->AddFixedObject(this);

	if (Model.GetType()->Obstacle) {
		const phBound *bound = Archetype->Bound;
		float minRadius = sqrtf(bound->Min.x * bound->Min.x + bound->Min.z * bound->Min.z);
		float maxRadius = sqrtf(bound->Max.x * bound->Max.x + bound->Max.z * bound->Max.z);
		Size = Max(minRadius, maxRadius) + 0.5f;
		Size = Clamp(Size, 1.0f, 3.0f);
		RAILNETWORK->Obstacles->Update(this);
	}
}

// Only the order of base and index in the addresses of the parts differs.
// Round 11 (3 variants): a reference or pointer to the part (62), LevelIndex in a local (27): worse than these 4 lines.
// 0x00477760
void mcBanger::Reset()
{
	Matrix34 matrix;
	GetStartMatrix(matrix);
	Matrix.Set(matrix);
	if (Animation) {
		Animation->Reset(this);
		Model.Prop.SetMatrix(Animation->Matrices, Model.Type->Far);
	} else {
		Model.Prop.SetMatrix(&Matrix, Model.Type->Far);
	}
	Model.Prop.SetVisible(true);

	if (LevelIndex != NoLevelIndex) {
		if (LevelIndex != StartLevelIndex)
			PHLEVEL->DeleteObject(LevelIndex);
		PHLEVEL->EnableObject(StartLevelIndex, 0);
	}
	for (int i = 0; i < Unknown0E; i++) {
		Parts[i].Prop.SetVisible(false);
		if (Parts[i].LevelIndex != NoLevelIndex)
			PHLEVEL->DeleteObject(Parts[i].LevelIndex);
	}
	for (i = 0; i < Model.Type->NumParticles; i++)
		BANGERPTX->Reset();
	Unknown0F = 0;
}

// 26 lines. 2 variants: the type named, Dot3x3 in place of Transform3x3: 28.
// Only the order of the products in the turned axis and base and index of one address (BirthRules[i]) differ.
// Round 9: collider->Matrix in place of GetMatrix() leaves 24 lines. 6 variants: no other is better.
// Round 8: TransformVector leaves 22 lines. 2 variants; first difference: base and index of BirthRules[i]. Limit reached.
// 0x004768F0
void mcBanger::Update(bool addParticles)
{
	if (addParticles) {
		for (int i = 0; i < Model.Type->NumParticles; i++) {
			mcBangerBirthRule *rule = Model.Type->BirthRules[i];
			if (rule->AlwaysOn) {
				AddParticles(i, 1.0f);
			} else if (rule->SprayAfterBroken && Unknown0F) {
				if (rule->SpewTimeLimit == 0.0f || GetTimeSinceBreak() < rule->SpewTimeLimit)
					AddParticles(i, 1.0f);
			}
		}
		if (Model.Type->HasEffect(mcBangerType::SPARK)) {
			const mcBangerBirthRule *rule = Model.Type->Spark;
			if (rule->AlwaysOn)
				AddSparks(1.0f);
			else if (rule->SprayAfterBroken && Unknown0F && (rule->SpewTimeLimit == 0.0f || !(GetTimeSinceBreak() > rule->SpewTimeLimit)))
				AddSparks(0.5f);
		}
	}

	if (Unknown0F & FLAG_BROKEN) {
		Model.Prop.SetMatrix(&Matrix, Model.Type->Far);
		if (Unknown0F & FLAG_BROKEN && Archetype->GetType() == mcArchetypeBreak::ARCHETYPE_BREAK) {
			int seconds = ((mcArchetypeBreak *)Archetype)->DisappearsAfterBreak;
			if (seconds > 0) {
				float time = seconds;
				if ((time > 1.0f || !Unknown0E) && GetTimeSinceBreak() >= time)
					Remove(false);
			}
		}
	}

	if (Animation) {
		Animation->Update(this);
		Matrix.Set(*Animation->Matrices);
		PHLEVEL->UpdateObject(LevelIndex);
	}

	if (Model.Type->Constrained) {
		mcHingeCollider *collider = (mcHingeCollider *)PHLEVEL->GetCollider(LevelIndex);
		if (collider) {
			Vector3 axis;
			TransformVector(axis, Model.Type->UnknownAxis114, *collider->Matrix);
			float angle = collider->RestoreAxis.Dot(axis);
			if (collider->Sleep->IsAsleep() && fabsf(angle) > 0.02f)
				collider->Sleep->Reset();
			if (collider->Sleep->IsAwake()) {
				phInertialCS *inertialCS = collider->InertialCS;
				float force = Model.Type->RotationDir.Dot(inertialCS->AngInertia) * Model.Type->RotationRestore * angle;
				Vector3 torque;
				torque.Set(Model.Type->RotationDir);
				torque.Scale(force);
				if (inertialCS)
					inertialCS->AddTorque(torque);
			}
		}
	}
}

// The load of NumParts stands a few instructions later, and the pointer to the phInertialCS is in ecx instead of eax. Everything else is the same.
// 0x00475A50
void mcBanger::AddSparks(float strength)
{
	const mcBangerType *type = Model.Type;
	Vector3 position = type->Spark->Position;
	char numParts = type->NumParts;
	Vector4 colorBirth;
	colorBirth.Set(1.0f, 1.0f, 1.0f, 1.0f);
	Vector4 colorDeath;
	colorDeath.Set(1.0f, 1.0f, 1.0f, 0.0f);

	Matrix34 matrix;
	if (numParts)
		matrix.Set(Parts[0].Matrix);
	else
		matrix.Set(Matrix);
	position.Dot(matrix);
	Vector3 velocity(0.0f, 0.0f, 0.0f);

	if (Unknown0F) {
		phCollider *collider;
		if (numParts)
			collider = PHLEVEL->GetCollider(Parts[0].LevelIndex);
		else
			collider = PHLEVEL->GetCollider(LevelIndex);
		if (collider) {
			phInertialCS *inertialCS = collider->InertialCS;
			if (inertialCS)
				inertialCS->GetLocalVelocity(position, velocity, 0);
			else
				velocity.Zero();
		}
	} else {
		GetLocalVelocity(position, velocity);
	}
	velocity.Scale(datTimeManager::GetSeconds());

	float rate = type->Spark->EmitRate;
	int count = ScaleParticleCount((int)(rate * strength));
	const mcBangerBirthRule *rule = type->Spark;
	float life = rule->Life;
	Vector3 start;
	start.Subtract(position, velocity);
	FUN_005073f0(count, position, start, rule->Velocity, rule->VelocityVar, colorBirth, colorDeath, life,
		Matrix.d.y, rule->Keys[0].Radius.x);
	if (type->ParticleSound && !type->ParticleSound->IsPlaying())
		type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);
}

// Only one jump: retail merges the two conversions of GetCount into one, this code keeps both.
// 0x00474FC0
bool mcBangerFixed::Virtual18(phImpact *impact, phInst *other)
{
	float force = impact->GetTotalImpulse(this).Mag2();
	float strength = force * 0.00001f;
	if (force > 0.0f)
		force = sqrtf(force);
	if (strength > 1.0f)
		strength = 1.0f;

	if (Model.Type->HasEffect(mcBangerType::SPARK)) {
		Vector4 colorBirth;
		colorBirth.Set(1.0f, 1.0f, 1.0f, 1.0f);
		Vector4 colorDeath;
		colorDeath.Set(1.0f, 1.0f, 1.0f, 0.0f);
		Vector3 position;
		position = Model.Type->Spark->GetPosition();
		Matrix.Transform(position);
		int count = Model.Type->Spark->GetCount(strength);
		Vector3 velocity;
		GetLocalVelocity(position, velocity);
		velocity.Scale(datTimeManager::GetSeconds());
		if (Model.Type->Spark->MinForceToSpawn < force) {
			count = ScaleParticleCount(count);
			const mcBangerBirthRule *rule = Model.Type->Spark;
			float life = rule->Life;
			Vector3 end;
			end.Add(position, velocity);
			FUN_005073f0(count, position, end, rule->Velocity, rule->VelocityVar, colorBirth, colorDeath,
				life, Matrix.d.y, rule->Keys[0].Radius.x);
		}
		if (Model.Type->ParticleSound && !Model.Type->ParticleSound->IsPlaying())
			Model.Type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);
	}

	if (force > 500.0f)
		PlayBumpSound(force);
	for (int i = 0; i < Model.Type->NumParticles; i++) {
		if (Model.Type->BirthRules[i]->MinForceToSpawn < force)
			AddParticles(i, strength);
	}
	return true;
}

// 36 lines, all instructions, registers and the frame right: only the order of a few independent ones differs, first the multiplication by intensity.
// Round 11: rule declared only before SetColorBirth and the getters called on type->BirthRules[index] gives retail's lea for the two colours (54 lines
// before). 9 variants: scale of the light in two steps, in parentheses or named, a local for its type, lightColor by constructor or Set, the getters
// before the calculation: all worse. Round 8: 7 variants (colours assigned directly or one after the other, constructors in place
// of Set, the intensity as a local or in two steps): none better. First difference: the multiplication by amount, one mov too late.
// 0x00474940
void mcBangerFixed::AddParticles(int index, float strength)
{
	const mcBangerType *type = Model.Type;
	const Matrix34 &matrix = Matrix;
	float rate = type->BirthRules[index]->EmitRate;
	if (type->BirthRules[index]->ImpactStrengthAffectsSpawnRate)
		rate *= strength;
	int count = ScaleParticleCount((int)rate);
	Vector3 position;
	position = type->BirthRules[index]->GetPosition();
	position.Dot(matrix);
	if (type->ParticleSound && !type->ParticleSound->IsPlaying())
		type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);

	Vector4 oldBirth(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 oldDeath(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 birth(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 death(0.0f, 0.0f, 0.0f, 0.0f);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcLight *lights[2];
		lights[0] = 0;
		Vector4 ambient;
		ambient.Set(LEVEL->Conditions.AmbientLight);
		LEVEL->FindLights(position, lights, 2);
		float radius = LEVEL->Conditions.AmbientTweakRadius;
		float falloff = 1.0f / (radius * radius);
		float intensity = LEVEL->Conditions.AmbientTweakConstant * 1.4f;
		intensity *= 0.02f;
		if (lights[0]) {
			float amount = 1.0f - lights[0]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[0]->Type->Color;
				lightColor.Scale(amount * lights[0]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		if (lights[1]) {
			float amount = 1.0f - lights[1]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[1]->Type->Color;
				lightColor.Scale(amount * lights[1]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		Vector4 color;
		color = ambient;
		if (color.x > 1.0f)
			color.x = 1.0f;
		if (color.y > 1.0f)
			color.y = 1.0f;
		if (color.z > 1.0f)
			color.z = 1.0f;

		float emissive = type->BirthRules[index]->Emissive;
		color.x += (1.0f - color.x) * emissive;
		color.y += (1.0f - color.y) * emissive;
		color.z += (1.0f - color.z) * emissive;
		oldBirth = type->BirthRules[index]->GetColorBirth();
		oldDeath = type->BirthRules[index]->GetColorDeath();
		birth.Set(oldBirth.x * color.x, oldBirth.y * color.y, oldBirth.z * color.z, oldBirth.w);
		death.Set(oldDeath.x * color.x, oldDeath.y * color.y, oldDeath.z * color.z, oldDeath.w);
		mcBangerBirthRule *rule = type->BirthRules[index];
		rule->SetColorBirth(birth);
		rule->SetColorDeath(death);
		rule->ComputeColor();
	}
	BANGERPTX->Birth(position, count, matrix, Model.Type->BirthRules[index]);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcBangerBirthRule *rule = type->BirthRules[index];
		rule->SetColorBirth(oldBirth);
		rule->SetColorDeath(oldDeath);
		rule->ComputeColor();
	}
}

// Every calculation right and the size too, 270 lines left, nearly all from one choice: retail keeps lit in dl and stores the light's type at [esp + 0x4c]
// while it copies the colour, ours stores lit at [esp + 0x37]. With lit = true after the limit of amount only 194 lines are left, but retail sets it before
// (0x0047562A). Round 11, 10 variants: lit at the end of the block, locals for the light's type, the level and the conditions, Identity3x3() and a vector
// for start, birth and death by constructor or Set. What counted: birth = color and then w, the rule declared only before SetColorBirth, start.d.Set().
// 0x00475350
void mcBanger::AddParticles(int index, float strength)
{
	const mcBangerType *type = Model.Type;
	Matrix34 start;
	const Matrix34 *matrix;
	if (type->BirthRules[index]->InheritMatrix) {
		matrix = &Matrix;
	} else {
		// where it stood, without its rotation
		start.d.Set(Unknown44, Unknown42 * 0.01f - 200.0f, Unknown48);
		start.a.Set(1.0f, 0.0f, 0.0f);
		start.b.Set(0.0f, 1.0f, 0.0f);
		start.c.Set(0.0f, 0.0f, 1.0f);
		matrix = &start;
	}
	float rate = type->BirthRules[index]->EmitRate;
	if (type->BirthRules[index]->ImpactStrengthAffectsSpawnRate)
		rate *= strength;
	int count = ScaleParticleCount((int)rate);
	Vector3 position;
	position = type->BirthRules[index]->GetPosition();
	position.Dot(*matrix);
	if (type->ParticleSound && !type->ParticleSound->IsPlaying())
		type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);

	Vector4 oldBirth(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 oldDeath(0.0f, 0.0f, 0.0f, 0.0f);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcLight *lights[2];
		lights[0] = 0;
		Vector4 ambient;
		ambient.Set(LEVEL->Conditions.AmbientLight);
		LEVEL->FindLights(position, lights, 2);
		float radius = LEVEL->Conditions.AmbientTweakRadius;
		float falloff = 1.0f / (radius * radius);
		float intensity = LEVEL->Conditions.AmbientTweakConstant * 0.02f;
		bool lit = false;
		if (lights[0]) {
			float amount = 1.0f - lights[0]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				lit = true;
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[0]->Type->Color;
				lightColor.Scale(amount * lights[0]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		if (lights[1]) {
			float amount = 1.0f - lights[1]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				lit = true;
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[1]->Type->Color;
				lightColor.Scale(amount * lights[1]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		Vector4 color;
		color = lit ? ambient : LEVEL->Conditions.AmbientLight;
		color.x *= 1.5f;
		color.y *= 1.5f;
		color.z *= 1.5f;
		if (color.x > 1.0f)
			color.x = 1.0f;
		if (color.y > 1.0f)
			color.y = 1.0f;
		if (color.z > 1.0f)
			color.z = 1.0f;

		float emissive = type->BirthRules[index]->Emissive;
		color.x += (1.0f - color.x) * emissive;
		color.y += (1.0f - color.y) * emissive;
		color.z += (1.0f - color.z) * emissive;
		color.w += (1.0f - color.w) * emissive;
		oldBirth = type->BirthRules[index]->GetColorBirth();
		oldDeath = type->BirthRules[index]->GetColorDeath();
		Vector4 birth;
		birth = color;
		birth.w = oldBirth.w;
		Vector4 death;
		death = color;
		death.w = oldDeath.w;
		mcBangerBirthRule *rule = type->BirthRules[index];
		rule->SetColorBirth(birth);
		rule->SetColorDeath(death);
		rule->ComputeColor();
	}
	BANGERPTX->Birth(position, count, *matrix, Model.Type->BirthRules[index]);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcBangerBirthRule *rule = type->BirthRules[index];
		rule->SetColorBirth(oldBirth);
		rule->SetColorDeath(oldDeath);
		rule->ComputeColor();
	}
}

// This one is exact as soon as something calls it: its callers are all in this file.
// 0x00473F40
static int ScaleParticleCount(int count)
{
	if (count > 2) {
		int divisor = 0;
		if (CurrentRace.Unknown159)
			divisor = 1;
		if (LEVEL->FUN_00518000())
			divisor += 2;
		int scaled = count / (CurrentRace.NumViews + divisor);
		if (scaled < 1)
			scaled = 1;
		return scaled;
	}
	return count;
}

// 70 of about 700 instructions differ, in four places: the two copies of the spark's position, the order of the products in the two
// turned vectors (that of Init and Update too), one load after the call of Clamp, and which register holds the rule. 10 variants.
// A bound of the type FORCESPHERE that is no mcForceField keeps the glass still: the velocity is set to 0 before the test.
int Unknown00696854;									// how many bangers were too far away to break, only counted
extern phInst *BreakInsts[];							// 0x006C9038, what an instance breaks into, for the level
extern phCollider *BreakColliders[];					// 0x006C9060

// Round 9: Model.Type->Spark without a local leaves 44 lines. 5 variants; first difference: retail loads two members of Spark->Position before it stores.
// Round 8: TransformPoint leaves 40 lines. 4 variants; the same first difference. Limit reached.
// 0x00476C30
bool mcBanger::Break(phImpact *impact, phLevel *level, phBreakResult &result)
{
	if (!Model.Type->HasEffect(mcBangerType::GLASS) && !Model.Type->Constrained) {
		float distance2 = mcBangerManager::Get()->BreakDistance2;
		if (!IsPlayerNear(distance2)) {
			result.Type = phBreakResult::GONE;
			Model.Prop.SetVisible(false);
			Unknown00696854++;
			Unknown0F = FLAG_GONE;
			return true;
		}
	}

	Unknown0F = FLAG_BROKEN;
	Unknown0C = (unsigned short)(datTimeManager::GetElapsedTime() * 30.0f);
	if (Model.Type->HasEffect(mcBangerType::EXPLOSION))
		FUN_00508dd0(Matrix, 0.2f, 4.0f, 24000.0f, 7);

	if (Model.Type->HasEffect(mcBangerType::SPARK)) {
		Vector3 position;
		position = Model.Type->Spark->GetPosition();
		Matrix.Transform(position);
		float life = Model.Type->Spark->Life;
		Vector4 colorDeath;
		colorDeath.Set(1.0f, 1.0f, 1.0f, 0.0f);
		Vector4 colorBirth;
		colorBirth.Set(1.0f, 1.0f, 1.0f, 1.0f);
		FUN_005052b0((int)Model.Type->Spark->EmitRate, position, Model.Type->Spark->Velocity, Model.Type->Spark->VelocityVar,
			colorBirth, colorDeath, life, Matrix.d.y, Model.Type->Spark->Keys[0].Radius.x);
		if (Model.Type->ParticleSound && !Model.Type->ParticleSound->IsPlaying())
			Model.Type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);
		if (Model.Type->Spark->Life > 3.0f)
			PlayBreakSound(Model.Type->Spark->Life);
		else
			PlayBreakSound(20.0f);
	} else {
		PlayBreakSound(20.0f);
	}

	// the thing that hit it
	Vector3 velocity(ORIGIN);
	phInst *other = 0;
	phCollider *collider;
	if (impact) {
		if (impact->GetCollider(this)) {
			if (impact->GetCollider(this) == impact->ColliderA) {
				collider = impact->ColliderB;
				other = impact->InstB;
			} else {
				collider = impact->ColliderA;
				other = impact->GetInstA(-1);
			}
		} else {
			if (this == impact->GetInstA(-1)) {
				collider = impact->ColliderB;
				other = impact->InstB;
			} else {
				collider = impact->ColliderA;
				other = impact->GetInstA(-1);
			}
		}
		if (collider)
			velocity.Set(collider->InertialCS->Velocity);
	}

	if (Model.Type->HasEffect(mcBangerType::GLASS)) {
		Vector3 glassVelocity(0.0f, 0.0f, 0.0f);
		if (impact && impact->ColliderA)
			glassVelocity = impact->ColliderA->InertialCS->Velocity * 0.6f;
		mcGlass *glass = GLASSMGR->Find(this);
		Vector3 position(0.0f, 0.0f, 0.0f);
		Matrix34 matrix, inverse;
		matrix.Dot(Matrix, Model.Type->Glass->Matrix);
		inverse.Inverse(matrix);
		if (impact)
			position = impact->Contacts[0].PositionB;
		inverse.Transform(position);
		glassVelocity.Dot3x3(inverse);
		if (!impact) {
			glass->ImpactVelocity = Vector3(0.0f, 0.0f, 0.0f);
			glass->Impact = Vector3(0.0f, 0.0f, 0.0f);
			glass->ImpactRadius = 0.5f;
		} else if (other && other->Archetype->Bound->Type == phBound::FORCESPHERE) {
			glassVelocity.Set(0.0f, 0.0f, 0.0f);
			if (other->GetType() == mcForceField::FORCE_FIELD) {
				glassVelocity = Matrix.d - other->Matrix.d;
				float distance = glassVelocity.Mag();
				glassVelocity.Scale(1.0f / distance);
				glassVelocity.Scale(Clamp(1.0f - distance * 0.05f, 0.0f, 1.0f) * 17.0f);
				inverse.Transform3x3(glassVelocity);
			}
			glass->ImpactVelocity = glassVelocity;
			glass->Impact = Vector3(0.0f, 0.0f, 0.0f);
			glass->ImpactRadius = 5.0f;
		} else {
			glass->ImpactVelocity = glassVelocity;
			glass->Impact = position;
			glass->ImpactRadius = 1.5f;
		}
		glass->Shatter();
	}

	// The particles fly with that thing.
	Vector3 localVelocity;
	Matrix.UnTransform3x3(velocity, localVelocity);
	Vector3 ruleVelocity(ORIGIN);
	int i;
	for (i = 0; i < Model.Type->NumParticles; i++) {
		mcBangerBirthRule *rule = Model.Type->BirthRules[i];
		bool inherit = rule->InheritCollisionVelocity;
		if (inherit) {
			ruleVelocity.Set(rule->Velocity);
			rule->Velocity = ruleVelocity + localVelocity;
		}
		AddParticles(i, 1.0f);
		if (inherit)
			Model.Type->BirthRules[i]->Velocity = ruleVelocity;
	}

	if (Unknown0E) {
		result.Type = phBreakResult::PARTS;
		result.Count = Unknown0E;
		Model.Prop.SetVisible(false);
		for (i = 0; i < Unknown0E; i++) {
			mcBangerPart *part = &Parts[i];
			part->Matrix.Set(Matrix);
			Vector3 position;
			TransformPoint(position, part->Offset, part->Matrix);
			part->Matrix.d.Set(position);
			part->Prop.SetMatrix(&part->Matrix, false);
			part->Prop.SetVisible(true);
			part->SetFlags(0x10, true);
			part->Parent = this;
			BreakInsts[i] = part;
		}
		return true;
	}

	if (Model.Type->Animated) {
		result.Type = phBreakResult::ANIMATED;
		return false;
	}

	if (Model.Type->Constrained) {
		mcHingeCollider *hinge = HINGECOLLIDERMGR.Get();
		if (!hinge)
			return false;
		hinge->SetInst(this);
		hinge->InitInertia();
		hinge->Sleep->Restart();
		phConstrainedICS *inertialCS = (phConstrainedICS *)hinge->InertialCS;
		inertialCS->SetRotationDOF(1, Model.Type->RotationDir);
		Matrix34 start;
		GetStartMatrix(start);
		inertialCS->SetRotationLimit(Model.Type->GetRotationLim(), &start);
		inertialCS->SetTranslationDOF(0, Vector3(0.0f, 1.0f, 0.0f));
		hinge->Reset();
		hinge->StartTime = datTimeManager::GetElapsedTime();
		Matrix.Transform3x3(Model.Type->UnknownAxis108, hinge->RestoreAxis);
		level->AddActiveObject(hinge, false);
		result.Count = 1;
		BreakColliders[0] = hinge;
		result.Type = phBreakResult::COLLIDER;
		return true;
	}

	SetFlags(8, true);
	if (Archetype->GetType() == mcArchetypeBreak::ARCHETYPE_BREAK) {
		short seconds = ((mcArchetypeBreak *)Archetype)->DisappearsAfterBreak;
		if (seconds > 0 && seconds <= 1) {
			result.Type = phBreakResult::GONE;
			Model.Prop.SetVisible(false);
			return true;
		}
	}
	result.Type = phBreakResult::SELF;
	return true;
}
