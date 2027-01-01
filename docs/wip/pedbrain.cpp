// The functions of src/mcped/pedbrain.cpp that do not match yet.
#include "mcped/pedbrain.h"

#include "mcgame/playermgr.h"
#include "mcped/ped.h"
#include "vector/mathutil.h"

// How a person sees a car. The danger grows with the speed of the car, the cosine is that of the angle in which it counts.
static float MinDangerSpeed = 0.0f;                      // 0x006736E0
static float MaxDangerSpeed = 50.0f;
static float MinSeeDistance = 3.0f;
static float MaxSeeDistance = 50.0f;
static float MinJumpDistance = 2.5f;                     // 0x006736F0
static float MaxJumpDistance = 40.0f;
static float AheadWidth = 0.5f;
static float MinCosine = 0.9f;
static float MaxCosine = 0.98f;

// The structure is right. 17 instructions differ: in the three dot products with offset the exe loads offset first and multiplies by the other
// vector, and the z of relative stays on the x87 stack longer. Changing the sides of Dot changes nothing. 10 variants.
// Round 9: Dot/DotProduct in all three places, Normalize, offset and relative initialized: no change or worse.
// 0x005461C0
int mcPedBrain::FindDanger()
{
	if (!PLAYERMGR->IsValid(Player))
		return DANGER_NONE;
	const mcCar *car = PLAYERMGR->GetPlayer(Player)->GetCar();
	if (car->GetSim()->Mode == 1)
		return DANGER_NONE;

	float t;
	if (MinDangerSpeed == MaxDangerSpeed) {
		t = 1.0f;
	} else {
		float random = Ped->GetRandom();
		t = ((random * 0.25f + 1.0f) * car->Sim->GetSpeed() - MinDangerSpeed) / (MaxDangerSpeed - MinDangerSpeed);
		if (t < 0.0f)
			t = 0.0f;
	}
	float jumpDistance = (MaxJumpDistance - MinJumpDistance) * t + MinJumpDistance;
	float cosine = (MaxCosine - MinCosine) * t + MinCosine;
	Vector3 offset;
	offset.Subtract(Ped->Model.GetPosition(), car->Sim->GetInst()->GetPosition());
	float distance = Mag(offset.z, offset.x);
	if (distance < (MaxSeeDistance - MinSeeDistance) * t + MinSeeDistance) {
		Vector3 velocity;
		if (car->Sim->GetICS())
			car->Sim->GetICS()->GetLocalVelocity(Ped->Model.GetPosition(), velocity, 0);
		else
			velocity.Zero();
		Vector3 relative;
		relative.Scale(Ped->Mover.Direction, Ped->Mover.Speed);
		if (velocity.Mag2() < 1.0f) {
			velocity = -car->GetBackward();
		} else {
			relative.Subtract(velocity);
			velocity.Scale(velocity.InvMag());
		}
		if (relative.Dot(offset) * (-1.0f / distance) >= 0.0f) {
			float invMag = offset.InvMag();
			if (velocity.Dot(offset) * invMag > cosine) {
				if (distance < jumpDistance) {
					Vector3 right(velocity.z, 0.0f, -velocity.x);
					float side = right.Dot(offset);
					if (fabsf(side) < AheadWidth)
						return DANGER_AHEAD;
					if (side < 0.0f)
						return DANGER_LEFT;
					return DANGER_RIGHT;
				}
				return DANGER_NEAR;
			}
			if (distance < MinJumpDistance)
				return DANGER_TOUCHING;
			if (distance < MinSeeDistance)
				return DANGER_NEAR;
		}
	}
	return DANGER_NONE;
}
