#include "mcgame/carmodel.h"
#include "core/new.h"
#include "core/output.h"
#include "data/callback.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/replay.h"
#include "data/timemgr.h"
#include "gfx/cubemap.h"
#include "gfx/dx9pipe.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "gfx/color.h"
#include "gfx/pipeline.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mceffects/carreflection.h"
#include "mceffects/exhaust.h"
#include "mceffects/mceffects.h"
#include "mceffects/mcshadow.h"
#include "mceffects/mcspotlight.h"
#include "mcgame/cardamage.h"
#include "mcgame/carsim.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mclevel/envmap.h"
#include "mclevel/level.h"
#include "model/getpivot.h"
#include "ph/collider.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "ph/material.h"
#include "snd_control/control3d.h"
#include "swptx/birth.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "vector/mathutil.h"
#include "vehicle/splash.h"
#include "vehicle/wheel.h"
#include "mcfe/cheatcodes.h"
#include "cranimation/bone.h"
#include "cranimation/skeldata.h"
#include "cranimation/skeleton.h"
#include "mcgame/cardriver.h"
#include "mcgame/carmodeltype.h"
#include "mcai/ambientvehicle.h"
#include "mceffects/chunks.h"
#include "mcgame/caraudio.h"
#include "ph/simulator.h"
#include "data/timer.h"
#include "mcgame/playermgr.h"
#include "mcgame/car.h"
#include "mclevel/glows.h"
#include "mclevel/light.h"
#include "mceffects/slipstream.h"
#include "vehicle/axle.h"
#include "vehicle/driver.h"
#include "vehicle/engine.h"
#include "vehicle/suspension.h"

// As in the source file.
inline bool IsInWater(const vehWheel *wheel)
{
	enum { PTX_WATER = 6 };
	return wheel->OnGround && (wheel->Material->PtxIndex[0] == PTX_WATER || wheel->Material->PtxIndex[1] == PTX_WATER);
}

// Only the place of a few loads differs. The compiler unrolls the loop, and only parameters of an inline function put t3 in
// memory as retail has it. 10 variants.
inline float Hermite(float t, float t2, float t3, float startTangent, float endTangent)
{
	return (t3 - 2.0f * t2 + t) * startTangent + (t3 - t2) * endTangent;
}

// The size of a drop at each moment of its life: it gets wider all the time, and higher and lower again.
// 0x004C59D0
void mcCarModel::ComputeRainRadius()
{
	for (int i = 0; i < swPtxBirthRule::KeyCount; i++) {
		float t = i * (1.0f / swPtxBirthRule::KeyCount);
		float height = Hermite(t, t * t, t * t * t, RainStartTangent, RainEndTangent);
		Rain->Rule->Keys[i].Radius.x = Lerp(t, RainStartWidth, RainEndWidth);
		Rain->Rule->Keys[i].Radius.y = height;
		Rain->Rule->Keys[i].Radius.y *= RainStretch;
	}
}

// How many particles to leave on the way, so that they touch.
static float MissileSpew;                               // 0x006993AC, our names
static float ExplosionSpew;
inline float GetSteps(float distance, float size)
{
	if (size < 0.05f)
		size = 0.05f;
	float steps = distance / size;
	if (steps < datTimeManager::GetTimeWarp())
		steps = datTimeManager::GetTimeWarp();
	return steps;
}


// 10 variants: the division of the distance by the size keeps the size on the stack in retail (fdiv st(1); fxch; fstp)
// Round 7: more than 40 variants (Max, ? :, inlines by value and by reference, /=): at best these 8 lines. The pair fdiv st(1); fxch; fstp comes when
// the quotient is not tested afterwards (aiRaceLine::GetReturnRadius 0x004B6CF0 is exact with it); with the test for the time warp we get fdivp.
// 0x004C4600
void mcCarModel::UpdateMissile()
{
	Vector3 velocity(MissileVelocity);
	Vector3 move = MissileVelocity * datTimeManager::GetSeconds();
	float distance = MissileVelocity.Mag() * datTimeManager::GetSeconds();
	float steps = GetSteps(distance, MissileFire->Rule->Keys[0].Radius.x);
	float fireLife = MissileFire->Rule->Life;
	float smokeLife = MissileSmoke->Rule->Life;
	if (steps < 5.0f) {
		float scale = 5.0f - steps;
		MissileFire->Rule->Life = fireLife * scale;
		MissileSmoke->Rule->Life = smokeLife * scale;
	}
	int count = (int)steps;
	MissileSpew += steps - count;
	if (MissileSpew > 1.0f) {
		int more = (int)MissileSpew;
		count += more;
		MissileSpew -= more;
	}
	Vector3 fireVelocity(MissileFire->Rule->Velocity);
	Vector3 smokeVelocity(MissileSmoke->Rule->Velocity);
	MissileFire->Rule->Velocity = fireVelocity + velocity * 0.75f;
	MissileSmoke->Rule->Velocity = smokeVelocity + velocity * 0.75f;
	Vector3 position = MissileMatrix.d + MissileMatrix.c * 0.4f;
	for (int i = 0; i < count; i++) {
		float t = i / (float)count;
		MissileFire->Position = position - move * t;
		MissileFire->Birth(1);
		MissileSmoke->Position = position - move * t;
		MissileSmoke->Birth(1);
	}
	MissileFire->Rule->Velocity = fireVelocity;
	MissileSmoke->Rule->Velocity = smokeVelocity;
	MissileFire->Rule->Life = fireLife;
	MissileSmoke->Rule->Life = smokeLife;
}

// 10 variants: only the same division as in UpdateMissile (and the padding of the loop, which follows from the size)
// Round 7: 14 more variants; 9 lines differ. See UpdateMissile.
// 0x004C73C0
void mcCarModel::UpdateExplosion()
{
	vehCarSim *carSim = CarSim;
	if (!carSim->Damage || !carSim->Damage->Exploded)
		return;
	Vector3 move = carSim->Collider->InertialCS->Velocity * datTimeManager::GetSeconds();
	float distance = carSim->GetSpeed() * datTimeManager::GetSeconds();
	float steps = GetSteps(distance, ExplosionFire->Rule->Keys[0].Radius.x);
	float fireLife = ExplosionFire->Rule->Life;
	float smokeLife = ExplosionSmoke->Rule->Life;
	if (steps < 5.0f) {
		float scale = 5.0f - steps;
		ExplosionFire->Rule->Life = fireLife * scale;
		ExplosionSmoke->Rule->Life = smokeLife * scale;
	}
	int count = (int)steps;
	ExplosionSpew += steps - count;
	if (ExplosionSpew > 1.0f) {
		int more = (int)ExplosionSpew;
		count += more;
		ExplosionSpew -= more;
	}
	Vector3 fireVelocity(ExplosionFire->Rule->Velocity);
	Vector3 smokeVelocity(ExplosionSmoke->Rule->Velocity);
	Vector3 position(0.0f, 0.0f, -1.0f);
	Matrix->Transform(position);
	Vector3 velocity;
	carSim->Collider->InertialCS->GetLocalVelocity(position, velocity, 0);
	ExplosionFire->Rule->Velocity = fireVelocity + velocity * 0.75f;
	ExplosionSmoke->Rule->Velocity = smokeVelocity + velocity * 0.75f;
	for (int i = 0; i < count; i++) {
		float t = i / (float)count;
		ExplosionFire->Position = position - move * t;
		ExplosionFire->Birth(1);
		ExplosionSmoke->Position = position - move * t;
		ExplosionSmoke->Birth(1);
	}
	ExplosionFire->Rule->Velocity = fireVelocity;
	ExplosionSmoke->Rule->Velocity = smokeVelocity;
	ExplosionFire->Rule->Life = fireLife;
	ExplosionSmoke->Rule->Life = smokeLife;
}

// 10 variants: order of the operands in one cross product and of the additions after LookAt
// Round 7: about 10 more variants; 18 lines differ. Round 8: 6 more (way.Set with the sum, LookAt with the sum, from + move), none better.
// 0x004CA500
void mcCarModel::Update()
{
	UpdatePanels();
	if (Exhaust)
		Exhaust->Update();
	GroundMatrix.Set(*Matrix);
	Vector3 start(Matrix->d);
	Vector3 end(Matrix->d);
	start.y += 0.5f;
	end.y -= 3.0f;
	phSegment probe;
	probe.Set(start, end);
	phIntersection ground;
	if (PHLEVEL->TestSegment(&probe, &ground, 0, 0x11)) {
		GroundMatrix.b = ground.Normal;
		GroundMatrix.a.Cross(GroundMatrix.b, Matrix->c);
		GroundMatrix.c.Cross(GroundMatrix.a, GroundMatrix.b);
		GroundMatrix.d = ground.Position;
		GroundMatrix.d.y += 0.05f;
		GroundFraction = ground.Distance;
	} else {
		GroundFraction = 1.0f;
		GroundMatrix.d.y = -10000.0f;
	}
	if (MissileActive) {
		UpdateMissile();
		float fall = -MissilePitch;
		if (fall < 0.0f)
			fall = 0.0f;
		MissileVelocity.y -= datTimeManager::GetSeconds() * fall * 90.0f;
		Vector3 move = MissileVelocity * datTimeManager::GetSeconds();
		{
			Vector3 ahead;
			ahead.Add(MissileVelocity, MissileMatrix.d);
			MissileMatrix.LookAt(ahead);
		}
		Vector3 from(MissileMatrix.d);
		Vector3 target = MissileMatrix.d + move * 4.0f;
		phSegment way;
		way.Set(from, target);
		phIntersection hit;
		if (PHLEVEL->TestSegment(&way, &hit, 0, 0x1f) && !MissileHit) {
			MissileHit = true;
			MissileTime = 0.0f;
		}
		MissileTime -= datTimeManager::GetSeconds();
		MissileMatrix.d += move;
		if (MissileTime <= 0.0f) {
			Matrix34 matrix;
			matrix.c = MissileMatrix.b;
			matrix.a.Set(MissileMatrix.a);
			if (MissileHit)
				matrix.b = MissileMatrix.c;
			else
				matrix.b = -MissileMatrix.c;
			matrix.d.Set(MissileMatrix.d);
			FUN_00508dd0(matrix, 0.4f, 4.0f, 24000.0f, -1);
			MissileActive = false;
			MissileHit = false;
			MissileSound->Stop();
		} else {
			MissileSound->SetPosition(Matrix->d);
		}
	}
	if (UnknownA164) {
		CopLightTime += datTimeManager::GetSeconds() * 9.0f;
		for (int i = 0; i < GetType()->NumCopLights; i++)
			CopLights[i].RotateY(datTimeManager::GetSeconds() * 15.0f);
	}
	DrawnTrunkAngle = UpdateTrunk();
}

// 10 variants: retail has the test of the right wheel in the first condition inlined, ours calls IsInWater there
// 0x004C5E50
void mcCarModel::UpdateWaterTrails()
{
	vehCarSim *carSim = CarSim;
	bool inWater = false;
	if (carSim->Fluid->IsActive())
		inWater = true;
	else if (IsInWater(carSim->WheelFrontLeft)) {
		if (carSim->WheelFrontRight && IsInWater(carSim->WheelFrontRight))
			inWater = true;
		else if (carSim->WheelFrontRight)
			inWater = true;
	}
	float amount = (carSim->Speed - 3.0f) * 0.1f;
	if (amount < 0.0f)
		amount = 0.0f;
	else if (amount > 1.0f)
		amount = 1.0f;
	Ripples.Update(*Matrix, inWater && SWPTX->Birth, amount);
	const Vector3 &left = carSim->WheelFrontLeft->WheelMatrix.d;
	Vector3 right(carSim->WheelFrontRight ? carSim->WheelFrontRight->WheelMatrix.d : left);
	Matrix34 matrix;
	matrix.Set3x3(*Matrix);
	matrix.a.Scale(-1.0f);
	matrix.d.Set(left);
	Matrix34 rightMatrix;
	rightMatrix.Set3x3(*Matrix);
	rightMatrix.d.Set(right);
	WaterTrails[0].Update(matrix, IsInWater(carSim->WheelFrontLeft) && SWPTX->Birth, amount);
	WaterTrails[1].Update(rightMatrix, IsInWater(carSim->WheelFrontRight ? carSim->WheelFrontRight : carSim->WheelFrontLeft) && SWPTX->Birth, amount);
	WaterTrails[0].Draw();
	WaterTrails[1].Draw();
}

// 10 variants: only the scheduling of the first sum (Matrix->a + up) differs, by one instruction. An inline
// accessor for phInertialCS::Velocity that returns a const reference makes no difference. Round 7: 10 more variants without effect. Round 8: 4 more; 12 lines differ.
// IsInWater is above.
// 0x004C6170
void mcCarModel::UpdateShallowWater()
{
	if (!ShallowWater)
		return;
	Rain->Position = Matrix->d;
	vehCarSim *carSim = CarSim;
	Vector3 move = carSim->GetICS()->Velocity * datTimeManager::GetSeconds();
	float amount = (carSim->Speed - 10.0f) * 0.04f;
	if (amount > 1.0f)
		amount = 1.0f;
	else if (amount < 0.0f)
		amount = 0.0f;
	Vector3 backLeft, backRight, frontLeft, frontRight;
	backLeft = carSim->WheelBackLeft->WheelMatrix.d;
	if (carSim->WheelBackRight)
		backRight = carSim->WheelBackRight->WheelMatrix.d;
	else
		backRight = carSim->WheelBackLeft->WheelMatrix.d;
	frontLeft = carSim->WheelFrontLeft->WheelMatrix.d;
	if (carSim->WheelFrontRight)
		frontRight = carSim->WheelFrontRight->WheelMatrix.d;
	else
		frontRight = carSim->WheelFrontLeft->WheelMatrix.d;
	float side = 4.0f * amount;
	Vector3 rightVelocity, leftVelocity;
	rightVelocity = carSim->GetICS()->Velocity;
	const Vector3 &up = Matrix->b;
	rightVelocity += (Matrix->a + up) * side;
	leftVelocity = carSim->GetICS()->Velocity;
	leftVelocity += (-Matrix->a + Matrix->b) * side;
	static float spew;                                   // 0x006993B0
	int count = (int)amount;
	spew += amount - count;
	if (spew > 1.0f) {
		int more = (int)spew;
		count += more;
		spew -= more;
	}
	if (count > 10)
		count = 10;
	for (int i = 0; i < count; i++) {
		float t = i / amount;
		ShallowWater->Rule->Velocity = leftVelocity;
		if (IsInWater(carSim->WheelBackLeft)) {
			ShallowWater->Position = backLeft + move * t;
			ShallowWater->Birth(1);
		}
		ShallowWater->Rule->Velocity = leftVelocity;
		if (IsInWater(carSim->WheelFrontLeft)) {
			ShallowWater->Position = frontLeft + move * t;
			ShallowWater->Birth(1);
		}
		ShallowWater->Rule->Velocity = rightVelocity;
		if (carSim->WheelBackRight) {
			if (IsInWater(carSim->WheelBackRight)) {
				ShallowWater->Position = backRight + move * t;
				ShallowWater->Birth(1);
			}
		} else if (IsInWater(carSim->WheelBackLeft)) {
			ShallowWater->Position = backRight + move * t;
			ShallowWater->Birth(1);
		}
		ShallowWater->Rule->Velocity = rightVelocity;
		if (carSim->WheelFrontRight) {
			if (IsInWater(carSim->WheelFrontRight)) {
				ShallowWater->Position = frontRight + move * t;
				ShallowWater->Birth(1);
			}
		} else if (IsInWater(carSim->WheelFrontLeft)) {
			ShallowWater->Position = frontRight + move * t;
			ShallowWater->Birth(1);
		}
	}
}

// 9 variants. The size of the frame is right, 45 of 686 instructions differ: retail adds the products of velocity.Dot3x3 and
// Mag in the order z, y, x (here x comes first), loads the three parts of velocity before it adds position to them for end, and
// has two neighbours swapped in the last block. velocity as a copy of direction (direction.Scale in both branches) gives the
// order z, y, x, but then the rest of the branches differs. Round 8, 10 more variants (? : into velocity, Set in the branches, other
// orders of the declarations): none better, 53 lines differ. It needs these headers too: mcai/ambientvehicle.h,
// mceffects/chunks.h, mcgame/car.h, mcgame/caraudio.h, ph/simulator.h.
// Round 9: 6 variants: none below 53 lines.
// 0x004C9A30
void mcCarModel::FireGuns(bool back)
{
	if (!HasWeapons)
		return;
	Vector3 position(Matrix->d);
	position += Matrix->b * 1.0f;
	if (CarSim->IsBike()) {
		position += Matrix->a * -0.3f;
		position += Matrix->c * -0.25f;
	} else {
		position += Matrix->a * GetRadius() * -0.2f;
		position += Matrix->c * GetRadius() * -0.5f;
	}
	Vector3 velocity;
	if (back)
		velocity = Matrix->c * 300.0f;
	else
		velocity = -Matrix->c * 300.0f;
	Matrix34 rotation;
	rotation.MakeRotate(Matrix->a, Random.frand(0.05f));
	velocity.Dot3x3(rotation);
	rotation.MakeRotate(Matrix->b, Random.frand(0.05f));
	velocity.Dot3x3(rotation);
	Vector3 end = position + velocity;
	Vector3 direction(velocity);
	direction.Normalize();
	phSegment way;
	way.Set(position, end);
	float life = 3.0f;
	phIntersection hit;
	if (PHLEVEL->TestSegment(&way, &hit, 0, 0x1f)) {
		Matrix34 matrix;
		matrix.b = hit.Normal;
		matrix.a.Cross(matrix.b, Matrix->c);
		matrix.c.Cross(matrix.a, matrix.b);
		matrix.d = hit.Position;
		BulletSmoke->Position = hit.Position;
		BulletSmoke->BirthRotated(1, matrix);
		BulletFlash->Position = hit.Position;
		BulletFlash->BirthRotated(1, matrix);
		life = (position - hit.Position).Mag() / velocity.Mag();
		if (LocalRandom.irand(10) == 0)
			FUN_005052b0(10, hit.Position, Vector3(0.0f, 2.5f, 0.0f), Vector3(7.0f, 2.5f, 4.0f), Vector4(1.0f, 1.0f, 0.5f, 1.0f),
				Vector4(1.0f, 1.0f, 0.5f, 0.0f), 1.0f, -1000.0f, 0.4f);
		CHUNKMGR->Add(3, 1.0f, hit.Position, Vector3(0.0f, 2.0f, 0.0f), Vector3(3.0f, 2.0f, 3.0f), 0.0f, 0.0f, 7);
		if (hit.Inst->GetType() == 7) {
			mcCar *car = (mcCar *)hit.Inst;
			car->GetDamage()->Hit(hit.Position, direction * 300000.0f * datTimeManager::GetSeconds(), 0, false, false);
			car->GetAudio()->Hit(LocalRandom.frand() * 20000.0f, false, true, false, -1);
		} else if (hit.Inst->GetType() == 6) {
			phBreakResult result;
			((aiAmbientVehicle *)hit.Inst)->Break(0, 0, result);
		}
		PHSIM->ApplyImpulse(hit.Inst->LevelIndex, direction * 30000.0f * datTimeManager::GetSeconds(), hit.Position, 0);
	}
	Vector3 shellVelocity(-1.0f, 4.0f, 0.0f);
	shellVelocity.Dot3x3(*Matrix);
	Vector3 shellPosition = position - CarSim->GetICS()->Velocity * (datTimeManager::GetSeconds() * 2.0f);
	shellVelocity += CarSim->GetICS()->Velocity * 0.9f;
	CHUNKMGR->Add(1, 1.0f, shellPosition, shellVelocity, Vector3(0.75f, 0.75f, 0.75f), 0.1f, 0.1f, 16);
	Vector3 tracerPosition = position - velocity * datTimeManager::GetSeconds() * LocalRandom.frand();
	CHUNKMGR->Tracers.Add(1, life, tracerPosition, velocity);
}

// Needs also cranimation/bone.h, skeldata.h, skeleton.h, mcfe/cheatcodes.h, mcgame/car.h, cardriver.h, carmodeltype.h. Declaration:
// private void UpdateEngineFire(). The name is ours.
// Round 8, 22 more variants: the same 1481 instructions and stack frame, 40 lines differ, only registers. First difference: from the read of
// Driver for the bone "head" to the end of that block our registers are one further in the order eax, edx, ecx. What helped: start by the
// constructor with four values, Velocity * 1.0f for the sparks, and 5.0f - steps written twice. No effect: the bone, its index or its
// matrix in a local, head by the copy constructor, head.d + head.b * 0.15f. With a local rider and no skeleton the registers at the end are
// right, but retail keeps the skeleton in edi.
// The smoke and the fire of an engine with much damage. On a bike, the head of the driver can burn.
// 0x004C77F0
void mcCarModel::UpdateEngineFire()
{
	mcCarDamage *damage = CarSim->Damage;
	if (!damage)
		return;
	bool fire = false;
	bool smoke = false;
	if (damage->Damage > damage->MaxDamage * (0.9f / 1.1f)) {
		if (!CarSim->Fluid->IsActive())
			fire = true;
		smoke = true;
	} else if (damage->Damage > damage->MaxDamage * (0.7f / 1.1f)) {
		smoke = true;
	}
	if (damage->Exploded) {
		fire = false;
		smoke = false;
	}
	vehCarSim *carSim = CarSim;
	int player = carSim->Damage->Car->Player;
	bool headFire = CurrentRace.Players[player].FUN_00540710();
	if (player == NETMGR->GetMyIndex())
		headFire = Unknown0069939C;
	if (headFire && carSim->IsBike()) {
		fire = true;
		smoke = true;
	} else if (!smoke && !fire) {
		return;
	}
	Vector3 move = carSim->GetICS()->Velocity * datTimeManager::GetSeconds();
	float distance = carSim->GetSpeed() * datTimeManager::GetSeconds();
	float steps = GetSteps(distance, EngineFire->Rule->Keys[0].Radius.x);
	float smokeDamage = damage->MaxDamage * (0.7f / 1.1f);
	float amount = (damage->Damage - smokeDamage) / (damage->MaxDamage - smokeDamage);
	if (headFire)
		amount = 1.0f;
	int i;
	for (i = 0; i < swPtxBirthRule::KeyCount; i++) {
		float t = i * (1.0f / (swPtxBirthRule::KeyCount - 1));
		if (t < 0.3333f) {
			Vector4 start(EngineSmoke->Rule->GetColorBirth().x, EngineSmoke->Rule->GetColorBirth().y, EngineSmoke->Rule->GetColorBirth().z, 0.0f);
			Vector4 end = EngineSmoke->Rule->GetColorBirth();
			Vector4 color;
			color.Lerp(t * (1.0f / 0.3333f), start, end);
			color.w *= amount;
			EngineSmoke->Rule->Keys[i].Color = PackColor(color);
		} else {
			Vector4 end = EngineSmoke->Rule->GetColorDeath();
			Vector4 start = EngineSmoke->Rule->GetColorBirth();
			Vector4 color;
			color.Lerp((t - 0.3333f) * (1.0f / (1.0f - 0.3333f)), start, end);
			color.w *= amount;
			EngineSmoke->Rule->Keys[i].Color = PackColor(color);
		}
	}
	float fireLife = EngineFire->Rule->Life;
	float smokeLife = EngineSmoke->Rule->Life;
	if (steps < 5.0f) {
		EngineFire->Rule->Life = fireLife * (5.0f - steps);
		EngineSmoke->Rule->Life = smokeLife * (5.0f - steps);
	}
	int count = (int)steps;
	static float spew;                                   // 0x006993C4
	spew += steps - count;
	if (spew > 1.0f) {
		int more = (int)spew;
		count += more;
		spew -= more;
	}
	Vector3 fireVelocity(EngineFire->Rule->Velocity);
	Vector3 smokeVelocity(EngineSmoke->Rule->Velocity);
	Vector3 sparksVelocity(EngineSparks->Rule->Velocity);
	EngineFire->Rule->Velocity = carSim->GetICS()->Velocity * 0.75f + fireVelocity;
	EngineSmoke->Rule->Velocity = carSim->GetICS()->Velocity * 0.75f + smokeVelocity;
	EngineSparks->Rule->Velocity = carSim->GetICS()->Velocity * 1.0f + sparksVelocity;
	Vector3 position;
	if (headFire && carSim->IsBike()) {
		crSkeleton *skeleton = ((mcRider *)Driver)->Skeleton;
		Matrix34 head = *skeleton->Bones[skeleton->Data->FindBone("head", 0, 0)->Index].Global;
		position = head.b * 0.15f + head.d;
	} else {
		position = UnknownA160 ? GetType()->EngineFires[1].d : GetType()->EngineFires[0].d;
		Matrix->Transform(position);
	}
	for (i = 0; i < count; i++) {
		float t = i / (float)count;
		EngineFire->Position = position - move * t;
		if (fire)
			EngineFire->Birth(1);
		EngineSmoke->Position = position - move * t;
		if (smoke)
			EngineSmoke->Birth(1);
	}
	if (fire) {
		EngineSparks->Position = position;
		if (distance > 1.0f)
			EngineSparks->Birth(1);
	}
	EngineFire->Rule->Velocity = fireVelocity;
	EngineSmoke->Rule->Velocity = smokeVelocity;
	EngineSparks->Rule->Velocity = sparksVelocity;
	EngineFire->Rule->Life = fireLife;
	EngineSmoke->Rule->Life = smokeLife;
}

// 7 variants. 2827 of 2992 instructions are equal, and so is the order of all blocks. What differs: retail reads some floats back
// that it has just stored (matrix.c.z in Normalize, matrix.a in the second Cross, closed, Unknown96CC.w) where ours keeps them in
// a register, and it computes closed + 1 twice; the 0.0f of the red light is shared with the comparison; the frame is 8 bytes
// smaller. The two dead copies to pivot are in the exe.

// A guess: how many shadows of the lights a car has.
struct mcUnknown6C38A4 {
	int Unknown00[3];
	float Unknown0C;
};
extern mcUnknown6C38A4 *Unknown006C38A4;             // 0x006C38A4

unsigned int DrawStart;                              // 0x006993A4

inline float GetRandomFactor(float amount)
{
	float random = (LocalRandom.frand() - 0.5f) * 2.0f;
	return random * amount + 1.0f;
}
inline float DegToRad(float degrees) { return degrees * 0.01745f; }
inline gfxModel *GetBody(mcCarModelType *type, int lod) { return type->Bodies[lod]; }

// Round 8, 13 variants: frame 0x410, retail 0x40C; 3001 instructions, retail 2992; 109 lines differ without registers and stack slots.
// Include vehicle/driver.h before what brings in windows.h: its macro GetClassName gives vehDriver one more virtual function.
// First difference: retail reads Damage->Car a second time for Player. The array lights shares the slot of color and leftAim in
// retail, ours does not. closed + 1.0f is not shared between the aims and the size of the exhaust in retail, so the size is made in steps here.
// The three Normalize of feather.c and matrix.c and the read of Unknown96CC.w keep their value on the x87 stack in ours, not in retail.
// 0x004CAC30
void mcCarModel::Draw(int pass)
{
	if (MissileActive) {
		if (pass == 0x20) {
			gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
			if (GetType()->Rocket)
				GetType()->Rocket->Draw(MissileMatrix);
		} else if (pass == 0x40) {
			Matrix34 matrix(MissileMatrix);
			matrix.d = MissileMatrix.d + MissileMatrix.c * 0.5f;
			GLOWS->AddGlow(matrix, Vector4(1.0f, 1.0f, 0.5f, 0.75f), 1.0f, false, 2, 0.0f, 0.0f, 0.0f);
		}
	}
	Vector3 camera;
	camera = (const Vector3 &)gfxRenderState::GetCamera().d;
	float distance2 = Matrix->d.Dist2(camera);
	if (!IsInView() && pass != 0x100)
		return;
	if (distance2 > 500.0f * 500.0f)
		return;
	if (pass == 1)
		UpdateLod();
	int lod = CarLod;
	if (GetType()->NumPaints && (pass == 0x20 || pass == 1))
		GetType()->SetPaint(Paint);
	bool isBike = CarSim->IsBike();
	bool isOwn = !CarSim->Damage->Car->IsOpponent && PLAYERMGR->GetCurrent() == CarSim->Damage->Car->Player;
	int i, j, k;
	switch (pass) {
	case 0x10: {                                         // the shadow
		if ((!UnknownA176 || !VisibleInOwnView) && isOwn)
			break;
		if (lod != 0 && lod != 1)
			break;
		bool zTest = gfxRenderState::GetZTestEnable();
		gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
		bool zWrite = gfxRenderState::GetZWriteEnable();
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetZTestEnable(true);
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetColor(PackColor(1.0f, 1.0f, 1.0f, (1.0f - GroundFraction) * 0.5f));
		gfxRenderState::SetWorld(GroundMatrix);
		if (GetType()->Shadow)
			GetType()->Shadow->Draw(GetType()->Shadow->Shaders, 1);
		gfxRenderState::SetColor(0xffffffff);
		gfxRenderState::SetWorld(M34_IDENTITY);
		Shadow->Kind = isBike;
		int maxLights = 2;
		int numLights = 2;
		if (RAIN->Active) {
			maxLights = 0;
			numLights = 0;
		}
		int count = maxLights;
		if (!(Unknown006C38A4->Unknown0C < 3.0f))
			count = numLights;
		bool stencil = isOwn && CarSim->IsBike();
		if (count <= 0)
			break;
		mcLight *lights[2];
		LEVEL->FindLights(Matrix->d, lights, count);
		for (i = 0; i < count; i++) {
			if (lights[i]) {
				Matrix34 matrix(*Matrix);
				matrix.d.y += 0.1f;
				Matrix34 unused;
				float alpha = 1.0f;
				if (i >= numLights)
					alpha = Clamp(1.0f - Unknown006C38A4->Unknown0C * (1.0f / 3.0f), 0.0f, 1.0f);
				if (!UnknownA161) {
					Shadow->Draw((int)GetBody(GetType(), 1), (int)Matrix, 1, matrix, unused, lights[i]->Position, alpha * 0.5f, 6.0f, stencil);
				}
			}
		}
		gfxRenderState::SetBlendSet(blendSet, 128);
		gfxRenderState::SetZTestEnable(zTest);
		gfxRenderState::SetZWriteEnable(zWrite);
		break;
	}
	case 1: {                                            // the reflections on a wet road
		if (UnknownA161)
			break;
		if (UnknownA162 && lod == 0)
			DrawWaterReflection();
		Vector4 color(1.0f, 1.0f, 1.0f, 1.0f);
		GLOWS->AddRoadLights(0, *Matrix, GetType()->NumHeadlightGlows, GetType()->HeadlightGlows, 0.5f, 5.0f, GroundMatrix.d.y,
			GetType()->HeadlightGlowColors[0], true);
		color.Zero();
		color.x = 1.0f;
		color.w = 1.0f;
		if (CarSim->Brakes == 0.0f)
			color.x = 0.5f;
		GLOWS->AddRoadLights(0, *Matrix, 2, GetType()->TaillightGlows, 0.5f, 5.0f, GroundMatrix.d.y, color, true);
		if (UnknownA164 && GetType()->NumCopLights) {
			GLOWS->AddRoadLights(0, *Matrix, 1, &CopLights[0], 0.5f, 5.0f, GroundMatrix.d.y, Vector4(1.0f, 0.4f, 0.1f, 1.0f), true);
			GLOWS->AddRoadLights(0, *Matrix, 1, &CopLights[1], 0.5f, 5.0f, GroundMatrix.d.y, Vector4(1.0f, 0.4f, 0.1f, 1.0f), true);
			GLOWS->AddRoadLights(0, *Matrix, 1, &CopLights[2], 0.5f, 5.0f, GroundMatrix.d.y, Vector4(0.2f, 0.2f, 1.0f, 1.0f), true);
			GLOWS->AddRoadLights(0, *Matrix, 1, &CopLights[3], 0.5f, 5.0f, GroundMatrix.d.y, Vector4(0.2f, 0.2f, 1.0f, 1.0f), true);
		}
		break;
	}
	case 0x20: {
		if (UnknownA176 && (VisibleInOwnView || !isOwn)) {
			gfxRenderState::SetLighting(true);
			gfxCullMode cull = gfxRenderState::GetCull();
			gfxRenderState::SetCull(gfxCullNone);
			if (lod <= 2) {
				if (SWPTX->Birth) {
					UpdateRain();
					UpdateShallowWater();
					UpdateEngineFire();
					UpdateExplosion();
				}
				UpdateWaterTrails();
			}
			DrawStart = Timer::Ticks();
			mcLight::TurnOffAll();
			Vector4 light(0.0f, 0.0f, 0.0f, 0.0f);
			if (LEVEL)
				light = LEVEL->GetLight(Matrix->d, 1.0f, 10);
			SetUnknownA090(light);
			gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
			gfxRenderState::SetFog(true);
			bool hasPanels = GetType()->BodyOne == 0;
			Matrix34 panels[mcCarModelType::MaxPanels];
			for (i = 0; i < mcCarModelType::MaxPanels; i++) {
				if (GetType()->GetPanelModel(i, lod)) {
					if (!GetType()->Panels[i].Detached)
						panels[i].Dot(GetType()->Panels[i].Pivot, *Matrix);
					else
						panels[i].Set(GetType()->Panels[i].Collider->GetMatrix());
					if (i == mcCarModelType::PANEL_TRUNK &&
						GetType()->PanelStates[mcCarModelType::PANEL_TRUNK] >= mcCarModelType::PANEL_DAMAGED)
					{
						float angle = -DrawnTrunkAngle;
						panels[mcCarModelType::PANEL_TRUNK].Rotate(panels[mcCarModelType::PANEL_TRUNK].a, DegToRad(angle));
					}
				}
			}
			Matrix34 wheelMatrix;
			if (!UnknownA161) {
				if (lod <= 1 && Driver && !(Driver->Flags & vehDriver::FLAG_ACTIVE)) {
					gfxRenderState::SetWorld(gfxIdentity);
					Driver->Virtual28(0);
				} else if (lod <= 0 && Driver && GetType()->Drivers[lod] && !hasPanels) {
					gfxRenderState::SetWorld(Driver->DriverMatrix);
					GetType()->Drivers[lod]->Draw(GetType()->Drivers[lod]->Shaders, 0);
				}
				gfxRenderState::SetWorld(*Matrix);
				BeginReflection(true);
				if (!hasPanels) {
					if (lod == 0 || lod == 1) {
						if (GetType()->BodyOne)
							GetType()->BodyOne->Draw(GetType()->BodyOne->Shaders, 0);
					} else {
						GetType()->Bodies[lod]->Draw(GetType()->Bodies[lod]->Shaders, 0);
					}
				} else if (GetType()->Bodies[lod]) {
					GetType()->Bodies[lod]->Draw(GetType()->Bodies[lod]->Shaders, 0);
				}
				EndReflection();
				gfxRenderState::SetZWriteEnable(true);
				if (CarSim->Brakes != 0.0f && CarSim->Speed > 10.0f) {
					BrakeGlow += CarSim->Brakes * 0.012f;
					if (BrakeGlow > 1.0f)
						BrakeGlow = 1.0f;
				} else {
					if (CarSim->Speed <= 5.0f)
						BrakeGlow -= 0.005f;
					else
						BrakeGlow -= 0.0012f;
					if (BrakeGlow < 0.0f)
						BrakeGlow = 0.0f;
				}
				if (lod == 0 || lod == 1 || lod == 2) {
					for (i = 0; i < CarSim->WheelCount; i++) {
						if (GetType()->Wheels[i][lod]) {
							int isRight = CarSim->WheelCount == 4 && (i & 1);
							vehWheel *wheel = &CarSim->Wheels[i];
							wheelMatrix.Set(wheel->WheelMatrix);
							if (wheel->Center.z < 0.0f) {
								if (SuspensionLimitFront > 0.0f) {
									float over = SuspensionLimitFront - wheel->SuspensionDisp;
									if (over < 0.0f)
										wheelMatrix.d.AddScaled(wheel->WheelMatrix.b, over);
								}
							} else if (SuspensionLimitRear > 0.0f) {
								float over = SuspensionLimitRear - wheel->SuspensionDisp;
								if (over < 0.0f)
									wheelMatrix.d.AddScaled(wheel->WheelMatrix.b, over);
							}
							if (lod == 0 && GetType()->Hubs[i]) {
								gfxRenderState::SetWorld(wheelMatrix);
								GetType()->Hubs[i]->Draw(GetType()->Hubs[i]->Shaders, 0);
							}
							if (lod == 0 || lod == 1)
								wheelMatrix.Rotate(wheelMatrix.a, wheel->Rotation);
							if (isRight)
								wheelMatrix.Rotate(wheelMatrix.b, PI);
							gfxRenderState::SetWorld(wheelMatrix);
							if (lod == 0 && GetType()->BrakeDiscs[i]) {
								unsigned int ambient = gfxRenderState::GetAmbient();
								Vector4 cold;
								if (LEVEL)
									cold = light;
								else
									cold.Zero();
								Vector4 hot(1.0f, 0.4f, 0.2f, 1.0f);
								Vector4 color;
								color.Lerp(EaseOut(BrakeGlow), cold, hot);
								gfxRenderState::SetAmbient(PackColor(color.x, color.y, color.z));
								GetType()->BrakeDiscs[i]->Draw(GetType()->BrakeDiscs[i]->Shaders, 0);
								gfxRenderState::SetAmbient(ambient);
							}
							GetType()->Wheels[i][lod]->Draw(GetType()->Wheels[i][lod]->Shaders, 0);
						}
					}
				}
				if (lod == 0 || (lod == 1 && isBike)) {
					if (CarSim->ShockFrontLeft && GetType()->Shocks[0]) {
						gfxRenderState::SetWorld(CarSim->ShockFrontLeft->SuspensionMatrix);
						GetType()->Shocks[0]->Draw(GetType()->Shocks[0]->Shaders, 0);
					}
					if (CarSim->ShockFrontRight && GetType()->Shocks[1]) {
						gfxRenderState::SetWorld(CarSim->ShockFrontRight->SuspensionMatrix);
						GetType()->Shocks[1]->Draw(GetType()->Shocks[1]->Shaders, 0);
					}
					if (CarSim->ShockBackLeft && GetType()->Shocks[2]) {
						gfxRenderState::SetWorld(CarSim->ShockBackLeft->SuspensionMatrix);
						GetType()->Shocks[2]->Draw(GetType()->Shocks[2]->Shaders, 0);
					}
					if (CarSim->ShockBackRight && GetType()->Shocks[3]) {
						gfxRenderState::SetWorld(CarSim->ShockBackRight->SuspensionMatrix);
						GetType()->Shocks[3]->Draw(GetType()->Shocks[3]->Shaders, 0);
					}
				}
				if (lod == 0 || (lod == 1 && isBike)) {
					if (CarSim->ArmFrontLeft && GetType()->Arms[0]) {
						gfxRenderState::SetWorld(CarSim->ArmFrontLeft->SuspensionMatrix);
						GetType()->Arms[0]->Draw(GetType()->Arms[0]->Shaders, 0);
					}
					if (CarSim->ArmFrontRight && GetType()->Arms[1]) {
						gfxRenderState::SetWorld(CarSim->ArmFrontRight->SuspensionMatrix);
						GetType()->Arms[1]->Draw(GetType()->Arms[1]->Shaders, 0);
					}
					if (CarSim->ArmBackLeft && GetType()->Arms[2]) {
						gfxRenderState::SetWorld(CarSim->ArmBackLeft->SuspensionMatrix);
						GetType()->Arms[2]->Draw(GetType()->Arms[2]->Shaders, 0);
					}
					if (CarSim->ArmBackRight && GetType()->Arms[3]) {
						gfxRenderState::SetWorld(CarSim->ArmBackRight->SuspensionMatrix);
						GetType()->Arms[3]->Draw(GetType()->Arms[3]->Shaders, 0);
					}
				}
				if (lod == 0 || (lod == 1 && isBike)) {
					if (CarSim->AxleFront && GetType()->Axles[0]) {
						gfxRenderState::SetWorld(CarSim->AxleFront->AxleMatrix);
						GetType()->Axles[0]->Draw(GetType()->Axles[0]->Shaders, 0);
					}
					if (CarSim->AxleBack && GetType()->Axles[1]) {
						gfxRenderState::SetWorld(CarSim->AxleBack->AxleMatrix);
						GetType()->Axles[1]->Draw(GetType()->Axles[1]->Shaders, 0);
					}
				}
				if (lod == 0 || lod == 1) {
					if (CarSim->Engine && GetType()->Engine) {
						gfxRenderState::SetWorld(*CarSim->Engine->EngineVisualMatrixPtr);
						GetType()->Engine->Draw(GetType()->Engine->Shaders, 0);
					}
				}
				if (hasPanels)
					DrawPanels(panels, lod);
				CarSim->SSTurbo->Effect->Draw();
			}

			// The airbrakes and the flames of the exhaust follow the throttle, the steering and the brakes with a delay.
			Vector3 rightAim, leftAim;
			Matrix34 matrix;
			rightAim.x = 0.319f;
			rightAim.y = 0.721f;
			leftAim.x = -0.319f;
			leftAim.y = 0.721f;
			Unknown96CC.x += (CarSim->Throttle - Unknown96CC.x) * datTimeManager::GetSeconds() * 5.0f;
			float closed = 1.0f - Unknown96CC.x;
			rightAim.z = (closed + 1.0f) * 3.111f;
			leftAim.z = (closed + 1.0f) * 3.111f;
			Unknown96CC.y += (CarSim->Steering - Unknown96CC.y) * datTimeManager::GetSeconds() * 5.0f;
			float steering = Unknown96CC.y;
			Unknown96CC.z += (CarSim->Brakes - Unknown96CC.z) * datTimeManager::GetSeconds() * 3.0f;
			float brakes = Unknown96CC.z;
			float right = brakes;
			float left = brakes;
			if (steering < 0.0f) {
				float turn = steering * -1.0f;
				if (turn > brakes)
					left = turn;
			} else if (steering > 0.0f) {
				if (steering > brakes)
					right = steering;
			}
			left = Clamp(left * 2.0f, -1.0f, 1.0f);
			right = Clamp(right * 2.0f, -1.0f, 1.0f);
			float shake = (CarSim->Speed - 17.8816f) * 0.0010703f;
			if (shake < 0.0f)
				shake = 0.0f;
			left *= GetRandomFactor(shake);
			right *= GetRandomFactor(shake);
			brakes *= GetRandomFactor(shake);
			rightAim.x = steering * 0.5f + 0.319f;
			leftAim.x = steering * 0.5f - 0.319f;
			if (GetType()->HasAirbrakes && !UnknownA161) {
				Matrix34 pivot, feather;
				for (i = 0; i < 2; i++) {
					for (j = 0; j < 2; j++) {
						for (k = 0; k < 8; k++) {
							pivot = GetType()->Feathers[i][j][k];
							if (i)
								feather.c = rightAim - pivot.d;
							else
								feather.c = leftAim - pivot.d;
							feather.c.Normalize();
							feather.b = pivot.b;
							feather.d = pivot.d;
							feather.a.Cross(feather.b, feather.c);
							feather.b.Cross(feather.c, feather.a);
							feather.Dot(*Matrix);
							GetType()->FeatherModels[j]->Draw(feather);
						}
					}
				}
				BeginReflection(true);
				for (i = 0; i < 2; i++) {
					for (j = 0; j < 2; j++) {
						pivot = GetType()->Airbrakes[i][j];
						float angle;
						if (j == 0)
							angle = i == 0 ? -left : -right;
						else
							angle = brakes;
						pivot.RotateX(angle);
						pivot.Dot(*Matrix);
						GetType()->AirbrakeModels[i][j]->Draw(pivot);
					}
				}
				EndReflection();
				for (i = 0; i < 2; i++) {
					for (j = 0; j < 2; j++) {
						for (k = 0; k < 2; k++) {
							Matrix34 lower = GetType()->Pistons[i][j][1][k];
							Matrix34 upper = GetType()->Pistons[i][j][0][k];
							float angle;
							if (j == 0)
								angle = i == 0 ? -left : -right;
							else
								angle = brakes;
							upper.d.Subtract(GetType()->Airbrakes[i][j].d);
							upper.d.RotateX(angle);
							upper.d.Add(GetType()->Airbrakes[i][j].d);
							pivot = GetType()->Pistons[i][j][1][k];
							matrix.c = lower.d - upper.d;
							matrix.c.Normalize();
							matrix.b = lower.b;
							matrix.d = lower.d;
							matrix.a.Cross(matrix.b, matrix.c);
							matrix.b.Cross(matrix.c, matrix.a);
							matrix.Dot(*Matrix);
							GetType()->PistonModels[1]->Draw(matrix);
							pivot = upper;
							matrix.c = upper.d - lower.d;
							matrix.c.Normalize();
							matrix.b = pivot.b;
							matrix.d = pivot.d;
							matrix.a.Cross(matrix.b, matrix.c);
							matrix.b.Cross(matrix.c, matrix.a);
							matrix.Dot(*Matrix);
							GetType()->PistonModels[0]->Draw(matrix);
						}
					}
				}
				for (i = 0; i < Exhaust->NumPipes; i++) {
					Matrix34 &pipe = Exhaust->Pipes[i];
					if (i)
						pipe.LookAt(rightAim);
					else
						pipe.LookAt(leftAim);
				}
				float size = closed;
				size += 1.0f;
				size *= 0.5f;
				Exhaust->Size = Vector3(size, size, 1.5f);
				Vector4 flame;
				flame.Set(0.55f - closed * 0.55f);
				Exhaust->Color = flame;
			}

			bool lighting = gfxRenderState::GetLighting();
			bool fog = gfxRenderState::GetFog();
			gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
			gfxCompare alphaCompare = gfxRenderState::GetAlphaCompare();
			gfxRenderState::SetLighting(false);
			gfxRenderState::SetZWriteEnable(false);
			gfxRenderState::SetFog(false);
			gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
			gfxRenderState::SetTexTransform(0, 0, false, 0, 0);
			gfxRenderState::SetLighting(lighting);
			gfxRenderState::SetBlendSet(blendSet, 128);
			gfxRenderState::SetAlphaCompare(alphaCompare);
			gfxRenderState::SetZWriteEnable(true);
			gfxRenderState::SetFog(fog);
			if (!UnknownA161) {
				for (i = 0; i < GetType()->NumCopLightsRear; i++) {
					matrix = GetType()->CopLightRearGeoms[i];
					matrix.Dot(*Matrix);
					if (Abs(i - CopLightTime) < 0.5f && UnknownA164)
						gfxRenderState::SetLighting(false);
					else
						gfxRenderState::SetLighting(true);
					GetType()->CopLightRearModels[i]->Draw(matrix);
				}
				gfxRenderState::SetLighting(true);
				unsigned int ambient = gfxRenderState::GetAmbient();
				if (UnknownA164)
					gfxRenderState::SetAmbient(0xffffffff);
				gfxRenderState::SetAlphaBlend(true);
				gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
				for (i = 0; i < GetType()->NumCopLights; i++) {
					if (&CopLights[i] && GetType()->CopLightModels[i]) {
						matrix.Dot(CopLights[i], *Matrix);
						GetType()->CopLightModels[i]->Draw(matrix);
					}
				}
				gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
				for (i = 0; i < GetType()->NumCopLightShells; i++) {
					Matrix34 matrix = GetType()->CopLightShells[i];
					matrix.Dot(*Matrix);
					GetType()->CopLightShellModels[i]->Draw(matrix);
				}
				gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
				Vector4 glow;
				if (LEVEL)
					glow.Lerp(0.35f, LEVEL->Conditions.AmbientLight, Vector4(1.0f, 1.0f, 1.0f, 1.0f));
				else
					glow.Set(0.75f, 0.75f, 0.75f, 1.0f);
				gfxRenderState::SetAmbient(PackColor(glow));
				for (i = 0; i < GetType()->NumTaillights; i++) {
					Matrix34 pivot = GetType()->Taillights[i];
					matrix = pivot;
					matrix.Dot(*Matrix);
					GetType()->TaillightModels[i]->Draw(matrix);
				}
				float change;
				if (CarSim->Brakes != 0.0f)
					change = 1.0f - Unknown96CC.w;
				else
					change = -Unknown96CC.w;
				Unknown96CC.w += change * 0.65f;
				Vector3 brakeColor;
				brakeColor.Lerp(Unknown96CC.w, (const Vector3 &)glow, Vector3(1.0f, 1.0f, 1.0f));
				gfxRenderState::SetAmbient(PackColor(brakeColor));
				for (i = 0; i < GetType()->NumBrakelights; i++) {
					Matrix34 pivot = GetType()->Brakelights[i];
					matrix = pivot;
					matrix.Dot(*Matrix);
					GetType()->BrakelightModels[i]->Draw(matrix);
				}
				for (i = 0; i < GetType()->NumReverseLights; i++) {
					Matrix34 pivot = GetType()->ReverseLights[i];
					matrix = pivot;
					matrix.Dot(*Matrix);
					GetType()->ReverseLightModels[i]->Draw(matrix);
				}
				gfxRenderState::SetAmbient(0xffffffff);
				for (i = 0; i < GetType()->NumHeadlights; i++) {
					Matrix34 pivot = GetType()->Headlights[i];
					matrix = pivot;
					matrix.Dot(*Matrix);
					GetType()->HeadlightModels[i]->Draw(matrix);
				}
				gfxRenderState::SetAmbient(ambient);
			}
			gfxRenderState::SetCull(cull);
		}
		LastMatrix.Set(*Matrix);
		Unknown58 = Matrix->d;
		break;
	}
	case 0x40: {                                         // the glows
		if (UnknownA161 && !isOwn)
			break;
		if (GetType()->AllBroken)
			break;
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		int numLights = 0;
		const Matrix34 *lights = GetType()->HeadlightGlows;
		unsigned short flags = LightFlags;
		if (flags & 1)
			numLights = GetType()->NumHeadlightGlows / 2;
		else
			lights++;
		if (flags & 2)
			numLights += GetType()->NumHeadlightGlows / 2;
		GLOWS->AddHeadlights(*Matrix, lights, numLights, GetType()->HeadlightGlowColors, isOwn);
		GLOWS->AddTailLights(*Matrix, GetType()->TaillightGlows, GetType()->NumTaillightGlows, Unknown96CC.w, isOwn);
		if (GetType()->NumCopLightsRear + 1.0f < CopLightTime)
			CopLightTime = -1.0f;
		if (UnknownA164 && !UnknownA161) {
			for (i = 0; i < GetType()->NumCopLightsRear; i++) {
				float distance = Abs(i - CopLightTime);
				if (distance > 1.0f)
					continue;
				Vector4 color(1.0f - distance, 1.0f - distance, 0.0f, 1.0f);
				Matrix34 matrix;
				matrix.Dot(GetType()->CopLightsRear[i], *Matrix);
				GLOWS->AddGlow(matrix, color, 0.5f, true, 2, 0.0f, 0.0f, 0.0f);
			}
			if (GetType()->NumCopLights) {
				Matrix34 matrix;
				matrix.Dot(CopLights[0], *Matrix);
				GLOWS->AddGlow(matrix, GetType()->CopLightColors[0], 1.0f, true, 7, 0.0f, 0.0f, 0.0f);
				matrix.Dot(CopLights[1], *Matrix);
				GLOWS->AddGlow(matrix, GetType()->CopLightColors[1], 1.0f, true, 7, 0.0f, 0.0f, 0.0f);
				matrix.Dot(CopLights[2], *Matrix);
				GLOWS->AddGlow(matrix, GetType()->CopLightColors[2], 1.0f, true, 7, 0.0f, 0.0f, 0.0f);
				matrix.Dot(CopLights[3], *Matrix);
				GLOWS->AddGlow(matrix, GetType()->CopLightColors[3], 1.0f, true, 7, 0.0f, 0.0f, 0.0f);
			}
		}
		unsigned char alphaRef = gfxRenderState::GetAlphaRef();
		bool zWrite = gfxRenderState::GetZWriteEnable();
		gfxRenderState::SetAlphaRef(0);
		gfxRenderState::SetZWriteEnable(true);
		gfxRenderState::SetAlphaRef(alphaRef);
		gfxRenderState::SetZWriteEnable(zWrite);
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		if (GetType()->HasAirbrakes) {
			for (i = 0; i < Exhaust->NumPipes; i++) {
				Vector4 color = Exhaust->GlowColorStart;
				color.Scale(Unknown96CC.x);
				Matrix34 matrix(Exhaust->Pipes[i]);
				matrix.d.Add(matrix.c * -0.5f);
				matrix.Dot(*Matrix);
				GLOWS->AddBrightGlow(matrix, color);
			}
		}
		if (lod < 2 && Exhaust)
			Exhaust->Draw();
		break;
	}
	case 0x100:                                          // the beams of the headlights
		if (gfxHasPixelShaders)
			break;
		if (!UnknownA161 || isOwn) {
			Matrix34 matrix(*Matrix);
			Matrix34 offset;
			offset.Identity();
			Headlights[0]->Unknown5C3560();
			Headlights[0]->Add(matrix, lod);
		}
		gfxRenderState::SetWorld(M34_IDENTITY);
		break;
	}
	Timer::Ticks();                                      // the result is not used
}
