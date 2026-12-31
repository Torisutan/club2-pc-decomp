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

// These draw a batch of squares that face the gfxRenderState::GetCamera().
void FUN_0057bf20(int count);			// begins a batch
int FUN_0057bf40(float value);		// rounds to the nearest integer
void FUN_0057bf60(int tile, float angle, float x, float y, float z, float width, float height, unsigned int color);
void FUN_0057c1f0();					// ends the batch
void FUN_0057c200(int columns);			// the number of tiles in a row of the texture

enum { BatchSize = 32 };

inline int RandomInt(int min, int max)
{
	return LocalRandom.irand() % (max - min + 1) + min;
}

// EXACT, but the compiler only keeps it together with swPtxPool::Draw.
inline int ClampColor(float value)
{
	return value >= 255.0f ? 255 : value <= 0.0f ? 0 : FUN_0057bf40(value);
}

// 0x00559770
static unsigned int LerpColor(unsigned int a, unsigned int b, float t, float opacity)
{
	float alphaA = (float)(a >> 24);
	float redA = (float)(a >> 16 & 0xFF);
	float greenA = (float)(a >> 8 & 0xFF);
	float blueA = (float)(a & 0xFF);
	float redB = (float)(b >> 16 & 0xFF);
	float greenB = (float)(b >> 8 & 0xFF);
	float blueB = (float)(b & 0xFF);
	float alphaB = (float)(b >> 24);
	float red = (redB - redA) * t + redA;
	float green = (greenB - greenA) * t + greenA;
	float blue = (blueB - blueA) * t + blueA;
	float alpha = ((alphaB - alphaA) * t + alphaA) * opacity;
	int redInt = ClampColor(red);
	int greenInt = ClampColor(green);
	int blueInt = ClampColor(blue);
	int alphaInt = ClampColor(alpha);
	return PackColor(redInt, greenInt, blueInt, alphaInt);
}

// Turns an index that is a little outside the table around.
inline int WrapKey(int key)
{
	if (key >= swPtxBirthRule::KeyCount)
		key -= swPtxBirthRule::KeyCount;
	if (key < 0)
		key += swPtxBirthRule::KeyCount;
	return key;
}

// The tile of a particle that goes through all of them, ten in a second.
inline int GetTile(int tile, short start, short end)
{
	if (start == end)
		return tile;
	int result = (int)(datTimeManager::GetElapsedTime() * 10.0f + tile);
	if (result > end)
		result = (result - start) % (end - start) + start;
	return result;
}

// Other registers: this is in ebp in the exe, in edi here. The count of the batch is in edi there.
// 0x00559A10
void swPtxPool::Draw(int)
{
	if (!ActiveCount)
		return;

	gfxCompare zCompare = gfxRenderState::GetZCompare();
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	bool zWrite = gfxRenderState::GetZWriteEnable();
	gfxRenderState::SetZWriteEnable(false);
	float unknown = gfxRenderState::GetUnknown008583E4();
	gfxRenderState::FUN_005ee8f0(0.0f);
	bool lighting = gfxRenderState::GetLighting();
	gfxRenderState::SetLighting(false);
	gfxCullMode cull = gfxRenderState::GetCull();
	gfxRenderState::SetCull(gfxCullNone);
	bool alphaBlend = gfxRenderState::GetAlphaBlend();
	gfxRenderState::SetAlphaBlend(true);
	gfxCompare alphaCompare = gfxRenderState::GetAlphaCompare();
	gfxRenderState::SetAlphaCompare(gfxCompareGreater);
	unsigned char alphaRef = gfxRenderState::GetAlphaRef();
	gfxRenderState::SetAlphaRef(0);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetFog(true);
	gfxRenderState::SetWorld(gfxIdentity);

	int count, inBatch;
	int drawn = 0;
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	gfxRenderState::SetTexture(Texture);
	FUN_0057c200(Columns);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	drawn = 0;
	inBatch = 0;
	count = VisibleCount;
	if (count >= BatchSize)
		count = BatchSize;
	if (VisibleCount) {
		FUN_0057bf20(count);
		for (int i = 0; i < VisibleCount; i++) {
			swPtxPoolParticle *particle = Visible[i];
			if (particle->Age <= 1.0f) {
				if (inBatch >= count) {
					count = VisibleCount - drawn;
					if (count >= BatchSize)
						count = BatchSize;
					if (!count)
						break;
					FUN_0057c1f0();
					FUN_0057bf20(count);
					inBatch = 0;
				}
				int key = FUN_0057bf40(particle->Age * swPtxBirthRule::KeyCount);
				float turn = particle->RotateSpeed * particle->Age * swPtxBirthRule::KeyCount;
				int angle = WrapKey(FUN_0057bf40(turn * -1.0f));
				swPtxBirthRule *rule = particle->Rule;
				int tile;
				if (rule->CycleFrames)
					tile = GetTile(particle->Tile, rule->StartTextureTile, rule->EndTextureTile);
				else
					tile = particle->Tile;
				FUN_0057bf60(tile, rule->Keys[angle].Angle, particle->Position.x, particle->Position.y, particle->Position.z,
					rule->Keys[key].Radius.x, rule->Keys[key].Radius.y, LerpColor(particle->ColorBirth, particle->ColorDeath, particle->Age, 1.0f));
				drawn++;
				inBatch++;
			}
		}
		FUN_0057c1f0();
	}
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	drawn = 0;
	inBatch = 0;
	count = VisibleBlend2Count;
	if (count >= BatchSize)
		count = BatchSize;
	if (VisibleBlend2Count) {
		FUN_0057bf20(count);
		for (int i = 0; i < VisibleBlend2Count; i++) {
			swPtxPoolParticle *particle = VisibleBlend2[i];
			if (particle->Age <= 1.0f) {
				if (inBatch >= count) {
					count = VisibleBlend2Count - drawn;
					if (count >= BatchSize)
						count = BatchSize;
					if (!count)
						break;
					FUN_0057c1f0();
					FUN_0057bf20(count);
					inBatch = 0;
				}
				int key = (int)(particle->Age * swPtxBirthRule::KeyCount);
				float turn = particle->RotateSpeed * particle->Age * swPtxBirthRule::KeyCount;
			int angle = WrapKey((int)(turn * -1.0f));
				swPtxBirthRule *rule = particle->Rule;
				int tile;
				if (rule->CycleFrames)
					tile = GetTile(particle->Tile, rule->StartTextureTile, rule->EndTextureTile);
				else
					tile = particle->Tile;
				FUN_0057bf60(tile, rule->Keys[angle].Angle, particle->Position.x, particle->Position.y, particle->Position.z,
					rule->Keys[key].Radius.x, rule->Keys[key].Radius.y, LerpColor(particle->ColorBirth, particle->ColorDeath, particle->Age, 1.0f));
				drawn++;
				inBatch++;
			}
		}
		FUN_0057c1f0();
	}

	gfxRenderState::SetZCompare(zCompare);
	gfxRenderState::SetZWriteEnable(zWrite);
	gfxRenderState::FUN_005ee8f0(unknown);
	gfxRenderState::SetLighting(lighting);
	gfxRenderState::SetCull(cull);
	gfxRenderState::SetAlphaBlend(alphaBlend);
	gfxRenderState::SetAlphaCompare(alphaCompare);
	gfxRenderState::SetAlphaRef(alphaRef);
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

		float offsetX, offsetY, offsetZ, velocityX, velocityY, velocityZ;
		offsetX = LocalRandom.frand(-rule->PositionVar.x, rule->PositionVar.x);
		offsetY = LocalRandom.frand(-rule->PositionVar.y, rule->PositionVar.y);
		offsetZ = LocalRandom.frand(-rule->PositionVar.z, rule->PositionVar.z);
		velocityX = LocalRandom.frand(-rule->VelocityVar.x, rule->VelocityVar.x);
		velocityY = LocalRandom.frand(-rule->VelocityVar.y, rule->VelocityVar.y);
		velocityZ = LocalRandom.frand(-rule->VelocityVar.z, rule->VelocityVar.z);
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

	float offsetX, offsetY, offsetZ, velocityX, velocityY, velocityZ;
	offsetX = LocalRandom.frand(-Rule->PositionVar.x, Rule->PositionVar.x);
	offsetY = LocalRandom.frand(-Rule->PositionVar.y, Rule->PositionVar.y);
	offsetZ = LocalRandom.frand(-Rule->PositionVar.z, Rule->PositionVar.z);
	velocityX = LocalRandom.frand(-Rule->VelocityVar.x, Rule->VelocityVar.x);
	velocityY = LocalRandom.frand(-Rule->VelocityVar.y, Rule->VelocityVar.y);
	velocityZ = LocalRandom.frand(-Rule->VelocityVar.z, Rule->VelocityVar.z);
	particle->Position.Set(offsetX + Position.x, offsetY + Position.y, offsetZ + Position.z);
	particle->Velocity.Set(velocityX + Rule->Velocity.x, velocityY + Rule->Velocity.y, velocityZ + Rule->Velocity.z);
	particle->Velocity.Add(Velocity);
	particle->RotateSpeed = LocalRandom.frand(-Rule->RotateVar, Rule->RotateVar);
	particle->Tile = RandomInt(Rule->StartTextureTile, Rule->EndTextureTile);
}

// The exe has Insert inlined here, although it calls it everywhere else. With __forceinline still other registers.
// 0x0055B0A0
void swPtxSystem::Reset()
{
	swPtxParticle *next;
	for (swPtxParticle *particle = Active->GetNext(Group->Particles); particle; particle = next) {
		next = particle->GetNext(Group->Particles);
		particle->Remove(Group->Particles);
		Active->Insert(particle, Group->Particles);
		particle->Position.y += 1000.0f;
	}
	Count = 0;
	Oldest = 0;
}

// Two instructions swapped: at the end of the loop the exe loads count before drawn.
// 0x0055B420
void swPtxSystem::DrawParticles()
{
	int drawn = 0;
	FUN_0057c200(Rule->Columns);
	swPtxParticle *particle = Active->GetNext(Group->Particles);
	while (drawn < Count) {
		int count = Count - drawn < BatchSize ? Count - drawn : BatchSize;
		FUN_0057bf20(count);
		for (int i = count - 1; i >= 0; i--) {
			int key = FUN_0057bf40(particle->Age * swPtxBirthRule::KeyCount);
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
		FUN_0057c1f0();
	}
}
