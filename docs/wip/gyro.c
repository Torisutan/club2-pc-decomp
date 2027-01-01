// Not exact: three functions of src/age/vehicle/gyro.c.
#include "vehicle/gyro.h"
#include "vehicle/sim.h"
#include "vehicle/drivetrain.h"
#include "vector/mathutil.h"

// The order of the products in the first two rows of Vector3::Dot differs, as in docs/wip/sim.c.
// Round 9: 5 variants: none below 8 lines.
// 0x00570DD0
void vehGyro::FUN_00570dd0(const Vector3 &force, const Vector3 &position)
{
	phInertialCS *inertialCS = CarSim->GetICS();
	inertialCS->ApplyCenterForce(force, position);
	Vector3 arm;
	arm.Dot(CarSim->CenterOfMass, inertialCS->Matrix);
	Vector3 torque;
	torque.Subtract(position, arm);
	torque.Cross(force);
	Vector3 axis;
	axis.Normalize(torque);
	arm.Subtract(position, inertialCS->Matrix.d);
	FUN_00570880(torque, arm, axis);
}

// 12 instructions: brakes has another stack slot, and retail multiplies with Drift and spin last. Everything else is right.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x00570980
void vehGyro::Update()
{
	float steering = CarSim->Steering;
	float brakes = CarSim->Brakes;
	float handbrake = CarSim->Handbrake;

	if (Turn > 0.0f) {
		float speed = -Drivetrain->AngVelocity;
		float yaw = CarSim->GetGroundContact() * fabsf(steering) * speed * steering * Turn;
		CarSim->GetICS()->AddYawAcceleration(-yaw);
	}

	if ((Flags & FLAG_DRIFT) && Drift > 0.0f && handbrake > 0.0f) {
		float speed = -Drivetrain->AngVelocity;
		float yaw = CarSim->GetGroundContact() * fabsf(steering) * speed * handbrake * steering * Drift;
		CarSim->GetICS()->AddYawAcceleration(-yaw);
	}

	if ((Flags & FLAG_SPIN) && brakes > 0.0f && (Spin180 > 0.0f || Reverse180 > 0.0f)) {
		float spin;
		if (Drivetrain->AngVelocity < 0.0f)
			spin = Spin180;
		else
			spin = Reverse180;
		float speed = -Drivetrain->AngVelocity;
		float yaw = CarSim->AllOnGround() * speed * brakes * steering * spin;
		CarSim->GetICS()->AddYawAcceleration(-yaw);
	}

	if (Flags & FLAG_LEAN) {
		if (handbrake > 0.0f && (Pitch > 0.0f || Roll > 0.0f)) {
			phInertialCS *inertialCS = CarSim->GetICS();
			float air = 1.0f - CarSim->GetGroundContact();
			if (!PitchSign)
				PitchSign = (short)Sign(inertialCS->Matrix.c.y);
			inertialCS->AddPitchAcceleration(fabsf(inertialCS->Matrix.c.y) * PitchSign * air * Pitch);
			if (!RollSign)
				RollSign = (short)Sign(inertialCS->Matrix.a.y);
			inertialCS->AddRollAcceleration(-(fabsf(inertialCS->Matrix.a.y) * Roll * RollSign * air));
		} else {
			PitchSign = 0;
			RollSign = 0;
		}
	}
}
