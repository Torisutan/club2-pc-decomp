// Functions of src/age/swptx/system.cpp that do not match yet.
#include "swptx/system.h"
#include "swptx/birth.h"
#include "core/new.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "vector/matrix34.h"
#include <stdlib.h>

inline int RandomInt(int min, int max)
{
	return LocalRandom.irand() % (max - min + 1) + min;
}

// The same as InitParticle, which has the same lines.
// 0x0055A0A0
void swPtxPool::Birth(const Vector3 &position, int count, swPtxBirthRule *rule)
{
	while (count) {
		swPtxPoolParticle &particle = Particles[Next];
		particle.Rule = rule;
		Vector4 birth;
		birth.Set(rule->ColorBirth);
		particle.ColorBirth = PackColor(birth);
		Vector4 death;
		death.Set(rule->ColorDeath);
		particle.ColorDeath = PackColor(death);
		particle.Age = 0.0f;

		float life = LocalRandom.frand(-rule->LifeVar, rule->LifeVar);
		life += rule->Life;
		if (life < 0.0f)
			life *= -1.0f;
		else if (life == 0.0f)
			life += rule->LifeVar * 0.5f;
		particle.AgeRate = 1.0f / life;

			float offsetX = LocalRandom.frand(-rule->PositionVar.x, rule->PositionVar.x);
		float offsetY = LocalRandom.frand(-rule->PositionVar.y, rule->PositionVar.y);
		float offsetZ = LocalRandom.frand(-rule->PositionVar.z, rule->PositionVar.z);
		float velocityX = LocalRandom.frand(-rule->VelocityVar.x, rule->VelocityVar.x);
		float velocityY = LocalRandom.frand(-rule->VelocityVar.y, rule->VelocityVar.y);
		float velocityZ = LocalRandom.frand(-rule->VelocityVar.z, rule->VelocityVar.z);
		particle.Position.Set(offsetX + position.x, offsetY + position.y, offsetZ + position.z);
		particle.Velocity.Set(velocityX + rule->Velocity.x, velocityY + rule->Velocity.y, velocityZ + rule->Velocity.z);
		particle.RotateSpeed = LocalRandom.frand(-rule->RotateVar, rule->RotateVar);
		particle.Tile = RandomInt(rule->StartTextureTile, rule->EndTextureTile);

		if (++Next >= Count)
			Next = 0;
		count--;
	}
}

// offsetZ: the exe adds with fadd and pops the lower limit afterwards, ours has faddp. After it only the order differs.
// Round 7 (3 variants): Vector3 locals for the offset and the velocity are much worse.
// Round 8 (4 variants): an inline helper for -var to var, the sums the other way round, Position.Set earlier: no better or much worse.
// Round 8, second part (3 variants, limit): the order of the six declarations, or each float with its value, change nothing.
// 0x0055A6E0
void swPtxSystem::InitParticle(swPtxParticle *particle)
{
	particle->Age = 0.0f;

	float life = LocalRandom.frand(-Rule->LifeVar, Rule->LifeVar);
	life += Rule->Life;
	if (life < 0.0f)
		life *= -1.0f;
	else if (life == 0.0f)
		life += Rule->LifeVar * 0.5f;
	particle->AgeRate = 1.0f / life;

	float offsetX = LocalRandom.frand(-Rule->PositionVar.x, Rule->PositionVar.x);
	float offsetY = LocalRandom.frand(-Rule->PositionVar.y, Rule->PositionVar.y);
	float offsetZ = LocalRandom.frand(-Rule->PositionVar.z, Rule->PositionVar.z);
	float velocityX = LocalRandom.frand(-Rule->VelocityVar.x, Rule->VelocityVar.x);
	float velocityY = LocalRandom.frand(-Rule->VelocityVar.y, Rule->VelocityVar.y);
	float velocityZ = LocalRandom.frand(-Rule->VelocityVar.z, Rule->VelocityVar.z);
	particle->Position.Set(offsetX + Position.x, offsetY + Position.y, offsetZ + Position.z);
	particle->Velocity.Set(velocityX + Rule->Velocity.x, velocityY + Rule->Velocity.y, velocityZ + Rule->Velocity.z);
	particle->Velocity.Add(Velocity);
	particle->RotateSpeed = LocalRandom.frand(-Rule->RotateVar, Rule->RotateVar);
	particle->Tile = RandomInt(Rule->StartTextureTile, Rule->EndTextureTile);
}

// Two instructions swapped: at the end of the loop the exe loads count before drawn.
// Round 7 (6 variants): Tried: count declared before the loop, a for loop, Min(), count + drawn.
// Round 8 (9 variants): if/else gives the same two lines; drawn += count after the end of the batch or in a for is worse.
// 0x0055B420
void swPtxSystem::DrawParticles()
{
	int drawn = 0;
	FUN_0057c200(Rule->Columns);
	swPtxParticle *particle = Active->GetNext(Group->Particles);
	while (drawn < Count) {
		int count = Count - drawn < BatchSize ? Count - drawn : BatchSize;
		fxBeginBillboards(count);
		for (int i = count - 1; i >= 0; i--) {
			int key = fxRoundToShort(particle->Age * swPtxBirthRule::KeyCount);
			float turn = particle->RotateSpeed * particle->Age * swPtxBirthRule::KeyCount;
			int angle = WrapKey((int)(turn * -1.0f));
			swPtxBirthRule *rule = Rule;
			int tile;
			short end = rule->EndTextureTile;
			if (rule->CycleFrames && rule->StartTextureTile != end) {
				tile = (int)(datTimeManager::GetElapsedTime() * 10.0f + particle->Tile);
				if (tile > rule->EndTextureTile)
					tile = (tile - rule->StartTextureTile) % (rule->EndTextureTile - rule->StartTextureTile) + rule->StartTextureTile;
			} else {
				tile = particle->Tile;
			}
			FUN_0057bf60(tile, rule->Keys[angle].Angle, particle->Position.x, particle->Position.y, particle->Position.z,
				rule->Keys[key].Radius.x, rule->Keys[key].Radius.y, rule->Keys[key].Color);
			particle = particle->GetNext(Group->Particles);
		}
		drawn += count;
		fxEndBillboards();
	}
}
