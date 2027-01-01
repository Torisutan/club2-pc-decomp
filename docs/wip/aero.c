// Not exact: vehAero::Update (0x00570F50) of src/age/vehicle/aero.c. 8 lines: the operands of two products of the rotation into the
// space of the car (retail loads AngVelocity.x first in the y and z rows), as in docs/wip/sim.c.
#include "vehicle/aero.h"
#include "vehicle/chassis.h"
#include "data/timemgr.h"
#include <math.h>

float GetSign(float value);

// Our name.
inline float SquareSigned(float x) { return fabsf(x) * x; }

// Round 7 (4 variants): UnTransform3x3 and Dot3x3Transpose, which are calls, are much worse.
// Round 8: DotProduct (12 to 30 lines), other dot methods and functions with out parameters in all orders (39) are worse than this (8).
// 0x00570F50
void vehAero::Update()
{
	phInertialCS *inertialCS = CarSim->GetICS();
	if (!(EnableAero & 1))
		return;

	float speed = CarSim->Speed;
	if (Scale > 0.0f) {
		Vector3 velocity;
		velocity.Set(inertialCS->AngVelocity.Dot(inertialCS->Matrix.a), inertialCS->AngVelocity.Dot(inertialCS->Matrix.b), inertialCS->AngVelocity.Dot(inertialCS->Matrix.c));

		float mag = fabsf(velocity.x);
		if (mag > 0.1f) {
			float damp = -(GetSign(velocity.x) * AngCDamp.x) - velocity.x * AngVelDamp.x - SquareSigned(velocity.x) * AngVel2Damp.x;
			if (fabsf(damp) * datTimeManager::GetSeconds() > mag)
				damp = -(datTimeManager::GetInvSeconds() * velocity.x);
			if (mag < 1.0f)
				damp *= mag;
			if (Scale != 1.0f)
				damp *= Scale;
			inertialCS->AddPitchAcceleration(damp);
		}

		mag = fabsf(velocity.y);
		if (mag > 0.1f) {
			float damp = -(GetSign(velocity.y) * AngCDamp.y) - velocity.y * AngVelDamp.y - SquareSigned(velocity.y) * AngVel2Damp.y;
			if (fabsf(damp) * datTimeManager::GetSeconds() > mag)
				damp = -(datTimeManager::GetInvSeconds() * velocity.y);
			if (mag < 1.0f)
				damp *= mag;
			if (Scale != 1.0f)
				damp *= Scale;
			inertialCS->AddYawAcceleration(damp);
		}

		mag = fabsf(velocity.z);
		if (mag > 0.1f) {
			float damp = -(GetSign(velocity.z) * AngCDamp.z) - velocity.z * AngVelDamp.z - SquareSigned(velocity.z) * AngVel2Damp.z;
			if (fabsf(damp) * datTimeManager::GetSeconds() > mag)
				damp = -(datTimeManager::GetInvSeconds() * velocity.z);
			if (mag < 1.0f)
				damp *= mag;
			if (Scale != 1.0f)
				damp *= Scale;
			inertialCS->AddRollAcceleration(damp);
		}
	}

	Vector3 force;
	if (speed > 15.0f) {
		force.Scale(inertialCS->Matrix.b, (speed * speed) * inertialCS->GetMass() * Down * -0.001f);
		int bottomedOut = CarSim->BottomedOut();
		if (bottomedOut)
			force.Scale(1.0f - (float)bottomedOut / CarSim->WheelCount);
		if (Scale < 1.0f)
			force.Scale(Scale);
		inertialCS->AddForce(force);
	}
	if (speed > 10.0f) {
		force.Scale(inertialCS->Velocity, inertialCS->GetMass() * Drag * speed * -0.001f);
		inertialCS->AddForce(force);
	}
}
