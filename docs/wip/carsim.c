// Not exact: functions of src/mcgame/carsim.c. UpdateInputs is one register away, see there.
#include "mcgame/carsim.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/cargyro.h"
#include "ph/archetype.h"
#include "ph/bound.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/mathutil.h"
#include "vehicle/aero.h"
#include "vehicle/drivetrain.h"
#include "vehicle/engine.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"

#define MPH_TO_MPS 0.447f	// not the exact value, as MPH in mathutil.h is
#define GRAVITY 9.8f

// A probe for the ground under a car. Our name.
static inline void SetGroundProbe(phSegment &segment, const Vector3 &position)
{
	segment.StartPos = position;
	segment.StartPos.y += 1.0f;
	segment.EndPos = position;
	segment.EndPos.y -= 3.0f;
	segment.Flag = 0;
}

// 0x004D2640: the same steps, but the ends of the probe are stored and read in another order.
// 0x004D2640
void vehCarSim::StandUp()
{
	Matrix34 matrix;
	matrix.Set(GetICS()->Matrix);

	phSegment segment;
	phIntersection intersection;
	SetGroundProbe(segment, matrix.d);
	if (PHLEVEL->TestSegment(&segment, &intersection, GetInst(), 0x10001)) {
		matrix.b.Set(intersection.Normal);
		matrix.d.Set(intersection.Position);
	} else
		matrix.b.Set(YAXIS);
	matrix.a.Cross(matrix.b, matrix.c);
	matrix.a.Normalize();
	matrix.c.Cross(matrix.a, matrix.b);
	matrix.d.Subtract(ModelOffset);

	GetICS()->Matrix.Set(matrix);
	GetICS()->SetVelocity(ORIGIN);
	GetICS()->SetAngVelocity(ORIGIN);
	if (Transmission->CurrentGear < vehTransmission::GEAR_FIRST)
		Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
}

// 0x004D3090: as above.
// 0x004D3090
void vehCarSim::PlaceOnGround()
{
	phSegment segment;
	phIntersection intersection;
	Vector3 start, end;
	start.Set(ResetPosition.x, ResetPosition.y + 1.0f, ResetPosition.z);
	end.Set(ResetPosition.x, ResetPosition.y - 3.0f, ResetPosition.z);
	segment.Set(start, end);
	if (PHLEVEL->TestSegment(&segment, &intersection, GetInst(), 0x10001)) {
		Vector3 position;
		position.Set(intersection.Position);
		Matrix34 matrix;
		matrix.Identity();
		matrix.c.RotateY(ResetRotation.y);
		matrix.b.Set(intersection.Normal);
		matrix.a.Cross(matrix.b, matrix.c);
		matrix.a.Normalize();
		matrix.c.Cross(matrix.a, matrix.b);
		matrix.c.Normalize();
		Vector3 rotation;
		rotation = matrix.GetEulers("zxy");
		SetResetPosition(position);
		SetResetRotation(rotation);
	}
}

// 0x004D32C0: the same instructions, but from "Engine->ThrottleInput = throttle" to the end of the HillHorsepowerFactor block and in the
// calls after it the registers are one further in the order eax, ecx, edx. The local names speed and rpm change the code: without them
// the operands of two instructions swap. Round 8, 8 variants: none better; 57 lines differ, 3 without the registers.
// Round 10, 7 variants: one more local (wheel, ics, engine, gear or several) swaps two operands of speed (99 lines), a local for the number of
// wheels 96. Limit reached.
// 0x004D32C0
void vehCarSim::UpdateInputs()
{
	int onGround = OnGround();
	if (Drivetrains->WheelCount)
		WheelSpeed = -(Drivetrains->Wheels[0]->Radius * Drivetrains->AngVelocity);

	if (Mode != MODE_DRIVE) {
		switch (Mode) {
		case MODE_UNKNOWN1:
			if (!(Locked & LOCKED_BURNOUT) && Throttle > 0.0f && Handbrake > 0.0f) {
				Transmission->SetForward();
				Handbrake = 1.0f;
			} else {
				Transmission->SetNeutral();
				Brakes = 1.0f;
			}
			if (!IsBike())
				Steering = 0.0f;
			break;
		case MODE_UNKNOWN2:
			Brakes = 1.0f;
			Throttle = 0.0f;
			Steering = 0.0f;
			Handbrake = 0.0f;
			break;
		case MODE_NEUTRAL:
			Brakes = 1.0f;
			Throttle = 0.0f;
			Steering = Sign(Steering);
			Handbrake = 1.0f;
			break;
		case MODE_WIPEOUT:
			Brakes = 0.5f;
			Throttle = 0.0f;
			Steering = Clamp(GetICS()->AngVelocity.z, -1.0f, 1.0f);
			Handbrake = 0.0f;
			break;
		}
		if (Nitro)
			Nitro->Stop();
		if (SSTurbo)
			SSTurbo->Stop();
		if (Mode != MODE_UNKNOWN1) {
			Burnout = 0.0f;
			BurnoutState = 0;
			IsBurningOut = 0;
		}
	} else {
		if (InputFlags & INPUT_NO_BRAKES) {
			Brakes = 0.0f;
			Handbrake = 0.0f;
		} else if (InputFlags & INPUT_FULL_BRAKES) {
			Brakes = 1.0f;
			Handbrake = 1.0f;
		}
		if (InputFlags & INPUT_FULL_THROTTLE)
			Throttle = 1.0f;
		else if (InputFlags & INPUT_NO_THROTTLE)
			Throttle = 0.0f;
		if (InputFlags & INPUT_FULL_LEFT)
			Steering = -1.0f;
		else if (InputFlags & INPUT_FULL_RIGHT)
			Steering = 1.0f;
		else if (InputFlags & INPUT_SWAP_STEERING)
			Steering = -Steering;
	}

	if (Nitro->Active)
		Throttle = 1.0f;
	else if (Transmission->CurrentGear == vehTransmission::GEAR_NEUTRAL || Transmission->CurrentGear == vehTransmission::GEAR_REVERSE) {
		float rpm = Engine->CurrentRPM;
		if (rpm > (Engine->MaxRPM + Engine->OptRPM) * 0.5f)
			Throttle = 0.1f;
	}

	float speed = GetICS()->Velocity.Dot(GetInst()->Matrix.c);
	float steeringFactor = GetSSSFactor(fabsf(speed));
	float steering = steeringFactor * Steering;
	float brakes = Brakes;
	float throttle = Throttle;
	if (IsBike() && Burnout > 0.0f && Handbrake > 0.0f)
		steering *= 0.1f;
	WheelFrontLeft->SetInputs(steering, brakes, 0.0f);
	if (WheelFrontRight)
		WheelFrontRight->SetInputs(steering, brakes, 0.0f);
	float handbrake = Handbrake;
	if (!IsBike())
		handbrake *= steeringFactor;
	WheelBackLeft->SetInputs(-steering, brakes, handbrake);
	if (WheelBackRight)
		WheelBackRight->SetInputs(-steering, brakes, handbrake);
	if (WheelExtraLeft)
		WheelExtraLeft->SetInputs(-steering, brakes, handbrake);
	if (WheelExtraRight)
		WheelExtraRight->SetInputs(-steering, brakes, handbrake);

	if (Transmission->ShiftDirection) {
		Engine->StopBoost();
		Transmission->Disengaged = true;
	} else if (Transmission->CurrentGear == vehTransmission::GEAR_NEUTRAL)
		Transmission->Disengaged = true;
	else if (IsBike() && Transmission->CurrentGear == vehTransmission::GEAR_REVERSE)
		Transmission->Disengaged = true;
	else {
		if (Transmission->Disengaged)
			Engine->StartBoost(0.0f);
		Transmission->Disengaged = false;
	}

	int i;
	if (Throttle <= 0.01f && Speed < 15.0f * MPH_TO_MPS) {
		if (StandstillBrake == 0.0f)
			StandstillBrake = 0.25f;
		StandstillBrake += 0.05f;
		if (StandstillBrake > 1.0f)
			StandstillBrake = 1.0f;
	} else if (Throttle > 0.01f)
		StandstillBrake = 0.0f;
	if (StandstillBrake > 0.0f) {
		for (i = 0; i < WheelCount; i++)
			Wheels[i].FUN_0056e720(StandstillBrake);
		Transmission->Disengaged = true;
	}

	// While a gyro turns the car over its nose or its tail, that is where its center of mass is.
	mcCarGyro *gyro = (mcCarGyro *)Damage->Car->Gyro;
	if (gyro->PitchSign == 1) {
		if (CenterOfMass.z == CenterOfMassZ) {
			Vector3 center;
			center.Set(CenterOfMass);
			center.z = WheelBackLeft->Center.z * 0.5f;
			SetCenterOfMass(center);
			float share = 2.0f / WheelCount;
			float weight = GetInst()->Archetype->GetGravityScale() * Mass * GRAVITY;
			for (i = 0; i < WheelCount; i++)
				Wheels[i].SetNormalLoad(weight * share);
		}
	} else if (gyro->PitchSign == -1) {
		if (CenterOfMass.z == CenterOfMassZ) {
			Vector3 center;
			center.Set(CenterOfMass);
			center.z = WheelFrontLeft->Center.z * 0.5f;
			SetCenterOfMass(center);
			float share = 2.0f / WheelCount;
			float weight = GetInst()->Archetype->GetGravityScale() * Mass * GRAVITY;
			for (i = 0; i < WheelCount; i++)
				Wheels[i].SetNormalLoad(weight * share);
		}
	}
	if (gyro->RollSign && CenterOfMass.z == CenterOfMassZ) {
		Vector3 center;
		center.Set(CenterOfMass);
		center.z = 0.0f;
		SetCenterOfMass(center);
		float share = 2.0f / WheelCount;
		float weight = GetInst()->Archetype->GetGravityScale() * Mass * GRAVITY;
		for (i = 0; i < WheelCount; i++)
			Wheels[i].SetNormalLoad(weight * share);
		Aero->Scale = LandingDampFactor;
	}
	if (!gyro->PitchSign && !gyro->RollSign && CenterOfMass.z != CenterOfMassZ) {
		Vector3 center;
		center.Set(CenterOfMass);
		center.z = CenterOfMassZ;
		SetCenterOfMass(center);
		for (i = 0; i < WheelCount; i++)
			Wheels[i].ComputeConstants();
	}
	if (WheelCount == 4) {
		if (!gyro->RollSign) {
			WheelFrontLeft->SteeringLimit = SteeringLimit;
			WheelFrontRight->SteeringLimit = SteeringLimit;
		} else {
			WheelFrontLeft->SteeringLimit = gyro->TwoWheelSteerLimit;
			WheelFrontRight->SteeringLimit = gyro->TwoWheelSteerLimit;
		}
	}

	if (!(Locked & LOCKED_BURNOUT) && !gyro->PitchSign && !gyro->RollSign && throttle > 0.0f && handbrake > 0.0f
		&& Transmission->CurrentGear > vehTransmission::GEAR_REVERSE && Speed < BurnoutThresholdSpeed && onGround > 0 && BurnoutState != 2) {
		Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
		if (Drivetrains->WheelCount == WheelCount) {
			Transmission->Disengaged = true;
			Transmission->FUN_005677e0(1);
		} else {
			if (Freetrain) {
				for (i = 0; i < Freetrain->WheelCount; i++)
					Freetrain->Wheels[i]->FUN_0056e720(2.0f);
			}
			for (i = 0; i < Drivetrains->WheelCount; i++)
				Drivetrains->Wheels[i]->FUN_0056e720(0.0f);
		}
		if (Burnout < 1.0f && !BurnoutState) {
			Vector3 center;
			center.Set(CenterOfMass);
			center.z = (DrivetrainType == DRIVETRAIN_REAR || DrivetrainType == DRIVETRAIN_ALL
				? WheelFrontLeft->Center.z : WheelBackLeft->Center.z) * 0.75f;
			center.y = 0.0f;
			SetCenterOfMass(center);
			for (i = 0; i < WheelCount; i++)
				Wheels[i].ComputeConstants();
			IsBurningOut = 1;
			Burnout += BurnoutIncreaseSpeed;
			if (Burnout > 1.0f)
				Burnout = 1.0f;
			if (GetInst()->Archetype->TypeFlags & 0x800)
				Damage->AddDamage(BurnoutDamageAmount * Burnout * 100.0f);
		} else {
			Vector3 center;
			center.Set(CenterOfMass);
			center.z = (DrivetrainType == DRIVETRAIN_REAR || DrivetrainType == DRIVETRAIN_ALL
				? WheelFrontLeft->Center.z : WheelBackLeft->Center.z) * 0.5f;
			center.y = 0.0f;
			SetCenterOfMass(center);
			for (i = 0; i < WheelCount; i++)
				Wheels[i].ComputeConstants();
			IsBurningOut = 1;
			BurnoutState = 1;
			Damage->AddDamage(BurnoutDamageAmount * Burnout * 100.0f);
		}
	} else {
		if (Transmission->CurrentGear == vehTransmission::GEAR_REVERSE)
			Burnout = 0.0f;
		IsBurningOut = 0;
		BurnoutState = 0;
		if (Burnout > 0.0f) {
			Vector3 center;
			center.Set(CenterOfMass);
			center.z = CenterOfMassZ;
			SetCenterOfMass(center);
			for (i = 0; i < WheelCount; i++)
				Wheels[i].ComputeConstants();
			if (onGround > 0 && Mode == MODE_DRIVE) {
				Vector3 boost;
				boost.Set(0.0f, 0.0f, 0.0f);
				for (i = 0; i < Drivetrains->WheelCount; i++) {
					if (Drivetrains->Wheels[i]->OnGround)
						boost.Subtract(Drivetrains->Wheels[i]->ContactMatrix.c);
				}
				boost.Normalize();
				boost.Scale(BurnoutBoostSpeed * throttle);
				if (GetICS())
					GetICS()->AddAcceleration(boost);
			}
			Burnout -= BurnoutDecreaseSpeed;
			if (Burnout < 0.0f)
				Burnout = 0.0f;
		}
	}

	Engine->ThrottleInput = throttle;
	if (HillHorsepowerFactor != 0.0f && WheelCount == 4) {
		if (fabsf(GetInst()->Matrix.a.y) > 0.7f)
			Engine->TorqueScale = HillHorsepowerFactor + 1.0f;
		else
			Engine->TorqueScale = 1.0f;
	}
	if (AeroDampFactor < 1.0f && (Mode == MODE_WIPEOUT || Mode == MODE_UNKNOWN2))
		Aero->Scale = AeroDampFactor;
	if (Aero->Scale < 1.0f || Mode == MODE_WIPEOUT || Mode == MODE_UNKNOWN2)
		SetGroundEffect(CarFrictionHandlingWipeout);
	else if (InputFlags & INPUT_GROUND_EFFECT)
		SetGroundEffect(10.0f);
	else
		SetGroundEffect(Unknown160);
	Steering = steering;
}
