// The file name is in the exe, next to its allocations.
#include "swptx/system.h"
#include "swptx/birth.h"
#include "core/new.h"
#include "data/timemgr.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "vector/matrix34.h"

// #line gives an allocation its original line number, which the exe holds.

int FUN_0057bf40(float value);		// rounds to the nearest integer

// 0x00559990
swPtxSystemBase::~swPtxSystemBase()
{
}

// 0x005599A0
swPtxPoolParticle::swPtxPoolParticle()
{
	Position.Set(0.0f, 0.0f, 0.0f);
	Velocity.Set(0.0f, 0.0f, 0.0f);
	AgeRate = 1.0f;
	Age = 1.5f;
	RotateSpeed = 0.0f;
	Rule = 0;
	ColorBirth = 0xFFFFFFFF;
	ColorDeath = 0xFFFFFFFF;
	Tile = 0;
}

// 0x005599E0
swPtxPool::~swPtxPool()
{
	delete[] Particles;
	delete[] VisibleBlend2;
	delete[] Visible;
}

inline float GetDistance(const Vector4 &plane, const Vector3 &point)
{
	return plane.x * point.x + plane.y * point.y + plane.z * point.z - plane.w;
}

// 0x00559F10
void swPtxPool::Update()
{
	float seconds = datTimeManager::GetSeconds();
	VisibleCount = 0;
	VisibleBlend2Count = 0;
	Vector4 plane;
	plane.ComputePlane((const Vector3 &)gfxRenderState::GetCamera().d, (const Vector3 &)gfxRenderState::GetCamera().c);
	ActiveCount = 0;
	for (int i = 0; i < Count; i++) {
		Particles[i].Age += seconds * Particles[i].AgeRate;
		if (Particles[i].Age <= 1.0f) {
			Particles[i].Velocity.y += seconds * Particles[i].Rule->Keys[0].Acceleration.y;
			Particles[i].Velocity.x *= 1.0f - seconds * Particles[i].Rule->Keys[0].Damping.x;
			Particles[i].Velocity.y *= 1.0f - seconds * Particles[i].Rule->Keys[0].Damping.y;
			Particles[i].Velocity.z *= 1.0f - seconds * Particles[i].Rule->Keys[0].Damping.z;
			Particles[i].Position.x += seconds * Particles[i].Velocity.x;
			Particles[i].Position.y += seconds * Particles[i].Velocity.y;
			Particles[i].Position.z += seconds * Particles[i].Velocity.z;
			Particles[i].Depth = -GetDistance(plane, Particles[i].Position);
			if (Particles[i].Depth > 1.0f) {
				if (Particles[i].Rule->BlendSet == 2)
					VisibleBlend2[VisibleBlend2Count++] = &Particles[i];
				else
					Visible[VisibleCount++] = &Particles[i];
			}
			ActiveCount++;
		}
	}
}

// 0x0055A4C0
void swPtxPool::Birth(const Vector3 &position, int count, const Matrix34 &matrix, swPtxBirthRule *rule)
{
	Vector3 velocity;
	velocity.Set(rule->Velocity);
	Vector3 velocityVar;
	velocityVar.Set(rule->VelocityVar);
	Vector3 positionVar;
	positionVar.Set(rule->PositionVar);
	Vector3 newVelocity, newVelocityVar, newPositionVar;
	newVelocity.Dot3x3(rule->Velocity, matrix);
	newVelocityVar.Dot3x3(rule->VelocityVar, matrix);
	newPositionVar.Dot3x3(rule->PositionVar, matrix);
	rule->Velocity = newVelocity;
	rule->VelocityVar = newVelocityVar;
	rule->PositionVar = newPositionVar;
	Birth(position, count, rule);
	rule->Velocity = velocity;
	rule->VelocityVar = velocityVar;
	rule->PositionVar = positionVar;
}

// 0x0055A6B0
void swPtxPool::Reset()
{
	for (int i = 0; i < Count; i++)
		Particles[i].Age = 1000.0f;
}

// 0x0055AA10
void swPtxSystem::BirthRotated(int count, const Matrix34 &matrix)
{
	Vector3 velocity;
	velocity.Set(Rule->Velocity);
	Vector3 velocityVar;
	velocityVar.Set(Rule->VelocityVar);
	Vector3 positionVar;
	positionVar.Set(Rule->PositionVar);
	Vector3 newVelocity, newVelocityVar, newPositionVar;
	newVelocity.Dot3x3(Rule->Velocity, matrix);
	newVelocityVar.Dot3x3(Rule->VelocityVar, matrix);
	newPositionVar.Dot3x3(Rule->PositionVar, matrix);
	Rule->Velocity = newVelocity;
	Rule->VelocityVar = newVelocityVar;
	Rule->PositionVar = newPositionVar;
	Birth(count);
	Rule->Velocity = velocity;
	Rule->VelocityVar = velocityVar;
	Rule->PositionVar = positionVar;
}

// 0x0055AC50
swPtxParticle *swPtxSystem::GetParticle(int index)
{
	return &Group->Particles[index];
}

// 0x0055AC60
void swPtxSystem::SetRule(const char *name)
{
	Rule = swPtxBirthRule::Get(name, false);
}

// 0x0055AC80
void swPtxSystem::SetCount(int count)
{
	if (!Group)
#line 1186
		Group = NEW swPtxGroup;
	if (Rule) {
		if (!count)
			count = Rule->NumInitialParticles;
		Rule->NumInitialParticles = count;
	}
	Group->Init(count);
	SpewCount = 1.0f;
	Active = Group->Active;
}

// 0x0055ACF0
void swPtxParticle::Insert(swPtxParticle *particle, swPtxParticle *particles)
{
	particle->Next = Next;
	particle->Previous = this - particles;
	if (Next != None)
		particles[Next].Previous = particle - particles;
	Next = particle - particles;
}

// 0x0055AD60
swPtxSystem::swPtxSystem()
{
	Group = 0;
	Rule = 0;
	Count = 0;
	MaxCount = 0xFFFF;
	SpewCount = 1.0f;
	Position.Zero();
	Velocity.Zero();
	Oldest = 0;
	Unknown34 = 0;
}

// 0x0055ADC0
swPtxSystem::~swPtxSystem()
{
	delete Group;
}

// 0x0055ADF0
swPtxPool::swPtxPool(int count)
{
#line 269
	Particles = NEW swPtxPoolParticle[count];
	VisibleBlend2 = NEW swPtxPoolParticle *[count];
	Visible = NEW swPtxPoolParticle *[count];
	Next = 0;
	Count = count;
	ActiveCount = 0;
	Texture = 0;
	VisibleBlend2Count = 0;
	VisibleCount = 0;
	Unknown20 = 0;
	Unknown24 = 0;
	Columns = 1;
}

// 0x0055AED0
void swPtxSystem::Birth(int count)
{
	if (!Rule)
		return;

	int i = 0;
	bool space = Count < Rule->NumInitialParticles && Count < MaxCount;
	swPtxParticle *particle = Group->Free->GetNext(Group->Particles);
	while (space && i < count && particle) {
		particle->Remove(Group->Particles);
		Active->Insert(particle, Group->Particles);
		if (!Oldest || Oldest == Active)
			Oldest = particle;
		i++;
		Count++;
		InitParticle(particle);
		particle = Group->Free->GetNext(Group->Particles);
		space = Count + i < Rule->NumInitialParticles && Count + i < MaxCount;
	}

	while (Rule->Recycle && i < count && (particle = Oldest) != 0) {
		Oldest = particle->GetPrevious(Group->Particles);
		particle->Remove(Group->Particles);
		Active->Insert(particle, Group->Particles);
		InitParticle(particle);
		if (Oldest == Active)
			Oldest = particle;
		i++;
	}
}

// 0x0055B1C0
void swPtxSystem::Update()
{
	if (!Rule)
		return;

	if (Rule->Rate != 0.0f) {
		float spew = datTimeManager::GetSeconds() * Rule->Rate + SpewCount;
		int count = (int)spew;
		SpewCount = spew - count;
		if (count)
			Birth(count);
	}

	swPtxParticle *next;
	swPtxParticle *particle = Active->GetNext(Group->Particles);
	Count = 0;
	float seconds = datTimeManager::GetSeconds();
	while (particle) {
		next = particle->GetNext(Group->Particles);
		particle->Age += seconds * particle->AgeRate;
		if (particle->Age <= 1.0f) {
			int key = FUN_0057bf40(particle->Age * swPtxBirthRule::KeyCount);
			particle->Velocity.x += seconds * Rule->Keys[key].Acceleration.x;
			particle->Velocity.y += seconds * Rule->Keys[key].Acceleration.y;
			particle->Velocity.z += seconds * Rule->Keys[key].Acceleration.z;
			particle->Velocity.x *= 1.0f - seconds * Rule->Keys[key].Damping.x;
			particle->Velocity.y *= 1.0f - seconds * Rule->Keys[key].Damping.y;
			particle->Velocity.z *= 1.0f - seconds * Rule->Keys[key].Damping.z;
			particle->Position.x += seconds * particle->Velocity.x;
			particle->Position.y += seconds * particle->Velocity.y;
			particle->Position.z += seconds * particle->Velocity.z;
			Count++;
		} else {
			if (Oldest == particle)
				Oldest = particle->GetPrevious(Group->Particles);
			particle->Remove(Group->Particles);
			Group->Free->Insert(particle, Group->Particles);
		}
		particle = next;
	}
}

// 0x0055B3D0
void swPtxSystem::Init(const char *rule, int count)
{
	delete Group;
	delete Rule;
	SetRule(rule);
	SetCount(count);
}

// 0x0055B610
void swPtxSystem::Draw(int)
{
	if (!Rule || !Count)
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
	bool fog = gfxRenderState::GetFog();
	gfxRenderState::SetFog(Rule->Fog);
	gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
	gfxRenderState::SetBlendSet((gfxBlendSet)Rule->BlendSet, 128);
	gfxCompare alphaCompare = gfxRenderState::GetAlphaCompare();
	gfxRenderState::SetAlphaCompare(gfxCompareGreater);
	unsigned char alphaRef = gfxRenderState::GetAlphaRef();
	gfxRenderState::SetAlphaRef(0);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	vglBindTexture(Rule->Texture);
	gfxRenderState::SetWorld(gfxIdentity);

	DrawParticles();

	gfxRenderState::SetZCompare(zCompare);
	gfxRenderState::SetZWriteEnable(zWrite);
	gfxRenderState::FUN_005ee8f0(unknown);
	gfxRenderState::SetLighting(lighting);
	gfxRenderState::SetCull(cull);
	gfxRenderState::SetAlphaBlend(alphaBlend);
	gfxRenderState::SetFog(fog);
	gfxRenderState::SetBlendSet(blendSet, 128);
	gfxRenderState::SetAlphaCompare(alphaCompare);
	gfxRenderState::SetAlphaRef(alphaRef);
}
