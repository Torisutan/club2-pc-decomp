// Functions of src/mceffects/slipstream.cpp that are not exact yet.
#include "../../src/mceffects/slipstream.cpp"

#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "mcgame/car.h"
#include "mcgame/carsim.h"
#include "model/getpivot.h"
#include "vehicle/wheel.h"

#include <math.h>

static unsigned int TrailColors[mcSlipstreamEffect::MaxTrailLength];	// 0x006C2428

// 2 lines (58 before): retail stores the models at [count], not at [i]. Left: the addresses of ModelPoints and Models are loaded in the other
// order before the last loop. Without the reference point the order is right, but this is copied first (4 lines). About 30 variants.
// 0x00514810
void mcSlipstreamEffect::LoadModels(const char *carName)
{
	Matrix34 matrix;
	char pivot[32];
	for (int i = 0; i < MaxTrails; i++) {
		formatf(pivot, sizeof(pivot), "smoke%d", i);
		if (PivotExists(carName, pivot)) {
			GetPivot(matrix, carName, pivot);
			AddTrail(matrix);
		}
	}

	char name[64];
	int count = 0;
	for (int i = 0; i < MaxTrails; i++) {
		formatf(name, sizeof(name), "%s_smoke_turbocharge%d_H", carName, i);
		Models[count] = gfxGetModel("model", name, 0, 0x142);
		if (Models[count])
			count++;
	}
	NumModels = count;
	for (int i = 0; i < NumModels; i++) {
		float smallest = 1000000.0f;
		Vector3 &point = ModelPoints[i];
		for (int j = 0; j < Models[i]->GetVertexCount(); j++) {
			Vector3 position;
			Models[i]->GetVertex(position, j);
			if (position.z < smallest)
				point = position;
		}
	}
}

// 13 variants. The products with y and z of the position are added in the other order. With position.Set(...) the order is right, but
// then the position is copied through another register.
// Round 9 (7 more): Transform, a reference to the trail or its position, = for Positions, position in the loop: 14 lines at best.
// 0x00514960
void mcSlipstreamEffect::Update(mcSlipstreamEffect *effect)
{
	UpdateSmoke();
	Unknown11C++;
	Vector3 position;
	for (int i = 0; i < NumTrails; i++) {
		position = Trails[i].d;
		position.Dot(*CarSim->Collider->Matrix);
		Positions[i][Next[i]].Set(position);
		Next[i]++;
		if (Next[i] >= TrailLength)
			Next[i] = 0;
	}
	Vector3 velocity;
	CarSim->GetICS()->GetLocalFilteredVelocity2(position, velocity);
	float speed = velocity.Mag();
	TextureOffset = fmodf(speed * datTimeManager::GetSeconds() * 0.025f + TextureOffset, 1.0f);
	Unknown0D7C = effect;
}

// 12 variants. Only the sum of index and i * 64 is made the other way round (lea eax, [edx + ebx]), in both loops.
// Another 5 and the automatic single edits: no change.
// 0x00514AE0
void mcSlipstreamEffect::Draw()
{
	carSSTurbo *turbo = CarSim->SSTurbo;
	if (turbo->Follower && turbo->Follower->IsOpponent && turbo->Car && turbo->Car->IsOpponent)
		return;
	if (AlwaysOn)
		Alpha = 1.0f;
	if (TrailLength < 4)
		return;
	if (Alpha < 0.01f)
		return;

	gfxRenderState::Default();
	gfxRenderState::SetCull(gfxCullClockwise);
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();
	Vector3 up;
	up.Scale((const Vector3 &)camera.b, SmokeSize);
	Vector3 side;
	side.Scale((const Vector3 &)camera.a, SmokeSize);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetTexture(TrailTexture);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	bool lighting = gfxRenderState::GetLighting();
	bool zWrite = gfxRenderState::GetZWriteEnable();
	gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	gfxRenderState::SetLighting(false);

	float step = -1.0f / TrailLength;
	Vector4 start;
	start.Set(SmokeStartColor);
	start.w *= Alpha;
	Vector4 change;
	change.x = (SmokeEndColor.x - start.x) / TrailLength;
	change.y = (SmokeEndColor.y - start.y) / TrailLength;
	change.z = (SmokeEndColor.z - start.z) / TrailLength;
	change.w = (SmokeEndColor.w - start.w) / TrailLength;
	Vector4 color;
	color = start;
	float offset = TextureOffset;
	for (int i = 0; i < TrailLength; i++) {
		TrailColors[i] = PackColor(color);
		offset += step;
		color.Add(change);
		if (color.w < 0.0f)
			color.w = 0.0f;
	}

	for (int i = 0; i < NumTrails; i++) {
		vglBegin(gfxTriangleStrip, TrailLength * 2);
		vglColor4f(start.x, start.y, start.z, 0.0f);
		int index = Next[i] - 1;
		for (int j = 0; j < TrailLength; j++) {
			if (index < 0)
				index = TrailLength - 1;
			vglTexCoord2f(offset, 0.0f);
			vgl_VERTEX_VCT1(Positions[i][index] + up);
			vglTexCoord2f(offset, 1.0f);
			vgl_VERTEX_VCT1(Positions[i][index] - up);
			index--;
			vglColor(TrailColors[j]);
		}
		vglEnd();

		vglBegin(gfxTriangleStrip, TrailLength * 2);
		vglColor4f(start.x, start.y, start.z, 0.0f);
		index = Next[i] - 1;
		for (int j = 0; j < TrailLength; j++) {
			if (index < 0)
				index = TrailLength - 1;
			vglTexCoord2f(offset, 0.0f);
			vgl_VERTEX_VCT1(Positions[i][index] + side);
			vglTexCoord2f(offset, 1.0f);
			vgl_VERTEX_VCT1(Positions[i][index] - side);
			index--;
			vglColor(TrailColors[j]);
		}
		vglEnd();
	}

	gfxRenderState::SetFog(true);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	gfxRenderState::SetZWriteEnable(zWrite);
	gfxRenderState::SetBlendSet(blendSet, 128);
	gfxRenderState::SetLighting(lighting);
}

// 10 variants. Only the products of four sums (the speed, the distance and the two points on the wheels) are added in another order.
// The smoke moves with the car. BurnoutTime starts again while the car is burning out.
// Round 9: Length() for the two sums, Dist(), Transform(): no change.
// 0x00514110
void mcSlipstreamEffect::UpdateSmoke()
{
	if (!SWPTX->Birth)
		return;

	if (CarSim->IsBurningOut)
		BurnoutTime = 0.034f;
	BurnoutTime -= datTimeManager::GetSeconds();

	phInertialCS *ics = CarSim->GetICS();
	Vector3 center;
	center.Set(ics->Matrix.d);
	if (CarSim->DrivetrainType == vehChassis::DRIVETRAIN_FRONT)
		center.Subtract(ics->Matrix.c * 2.5f);
	Vector3 velocity;
	ics->GetLocalVelocity(CarSim->WheelFrontLeft->WheelMatrix.d, velocity, 0);
	float age = fabsf(BurnoutTime - 0.034f);
	if (age > 1.0f)
		age = 1.0f;
	float amount = (1.0f - age) * 0.5f;
	float speed = velocity.Mag();
	float factor = speed * 0.1f;
	if (speed > 10.0f) {
		factor = 1.0f;
		velocity.Scale(10.0f / speed);
	}
	if (amount > 0.0f) {
		for (int i = 0; i < NumParticles; i++) {
			swPtxParticle *particle = Smoke->GetParticle(i);
			float distance = (center - particle->Position).Mag();
			if (distance < 2.0f)
				particle->Velocity.Lerp((1.0f - distance * 0.5f) * factor, particle->Velocity, velocity);
		}
	}

	if (BurnoutTime <= 0.0f)
		return;
	if (Unknown118 == 0) {
		vehWheel *left, *right;
		Vector3 offset;
		offset.Set(-0.1f, -0.5f, 0.3f);
		offset.Dot3x3(CarSim->GetInst()->Matrix);
		Vector3 position;
		position.Set(0.0f, 0.0f, 0.0f);
		if (CarSim->WheelCount == 4) {
			if (CarSim->DrivetrainType == vehChassis::DRIVETRAIN_REAR || CarSim->DrivetrainType == vehChassis::DRIVETRAIN_ALL) {
				left = CarSim->WheelBackLeft;
				right = CarSim->WheelBackRight;
				position.Dot(CarSim->Wheels[2].WheelMatrix);
			} else if (CarSim->DrivetrainType == vehChassis::DRIVETRAIN_FRONT) {
				left = CarSim->WheelFrontLeft;
				right = CarSim->WheelFrontRight;
				position.Dot(CarSim->Wheels[0].WheelMatrix);
			} else {
				left = 0;
				right = 0;
			}
		} else if (CarSim->WheelCount == 2) {
			left = right = CarSim->WheelBackLeft;
			position.Dot(CarSim->Wheels[1].WheelMatrix);
		} else {
			left = 0;
			right = 0;
		}
		position.Add(offset);
		Vector3 wheelVelocity;
		CarSim->GetICS()->GetLocalFilteredVelocity2(position, wheelVelocity);
		TextureOffset = fmodf(wheelVelocity.Mag() * datTimeManager::GetSeconds() * 0.025f + TextureOffset, 1.0f);
		CarSim->GetICS()->GetLocalFilteredVelocity2(position, wheelVelocity);

		Matrix34 leftMatrix;
		leftMatrix = left->WheelMatrix;
		Matrix34 rightMatrix;
		rightMatrix = right->WheelMatrix;
		rightMatrix.a.Scale(-1.0f);
		bool isBike = false;
		if (CarSim->IsBike())
			isBike = true;
		Vector3 slip;
		CarSim->GetICS()->GetLocalVelocity(left->Center, slip, 0);
		float births = slip.Mag() * datTimeManager::GetSeconds() * (1.0f / 30.0f);
		if (births < 0.5f)
			births = 0.5f;
		births += BirthCount;
		int count = (int)births;
		BirthCount = births - count;
		while (count > 0) {
			Vector3 point;
			point.Set(0.0f, -left->Radius, 0.0f);
			if (!isBike)
				point.RotateX(LocalRandom.frand() * (PI * 2.0f));
			point.Dot(left->WheelMatrix);
			Smoke->Position = point;
			Smoke->BirthRotated(1, leftMatrix);
			Vector3 point2;
			point2.Set(0.0f, -right->Radius, 0.0f);
			if (!isBike)
				point2.RotateX(LocalRandom.frand() * (PI * 2.0f));
			point2.Dot(right->WheelMatrix);
			Smoke->Position = point2;
			Smoke->BirthRotated(1, rightMatrix);
			count--;
		}
	}
	Unknown118++;
	if (Unknown118 == 7)
		Unknown118 = 0;
}
