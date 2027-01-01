// Not exact: functions of src/age/vehicle/chassis.c.
#include "vehicle/chassis.h"
#include "vehicle/aero.h"
#include "vehicle/axle.h"
#include "vehicle/bound.h"
#include "vehicle/collider.h"
#include "vehicle/drivetrain.h"
#include "vehicle/engine.h"
#include "vehicle/manager.h"
#include "vehicle/splash.h"
#include "vehicle/suspension.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "ph/level.h"
#include "ph/mathinertia.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include <string.h>

// 0x0056A090: 10 lines: in the third use of Handbrake retail loads both ends of the ?: and stores once, ours stores in each.
// With a double constant only the size of the constant differs.
// Round 7 (7 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 9: 2 variants: no change.
// Round 9: another variable for the back wheels, int and double constants, if in place of ?:: only 0.0 (double) gets to 2 lines (qword for dword).
// 0x0056A090
void vehChassis::UpdateInputs()
{
	float steering = Steering;
	float brakes = Brakes;
	float throttle = Throttle;
	float handbrake = Handbrake < 0.0f ? -Handbrake : 0.0f;
	WheelFrontLeft->SetInputs(steering, brakes, handbrake);
	if (WheelFrontRight)
		WheelFrontRight->SetInputs(steering, brakes, handbrake);

	handbrake = Max(Handbrake, 0.0f);
	WheelBackLeft->SetInputs(-steering, brakes, (Steering > 0.0f ? 1.0f - Steering : 1.0f) * handbrake);
	if (WheelBackRight)
		WheelBackRight->SetInputs(-steering, brakes, (Steering < 0.0f ? Steering + 1.0f : 1.0f) * handbrake);
	if (WheelExtraLeft)
		WheelExtraLeft->SetInputs(-steering, brakes, (Steering < 0.0f ? Steering + 1.0f : 1.0f) * handbrake);
	if (WheelExtraRight)
		WheelExtraRight->SetInputs(-steering, brakes, (Steering < 0.0f ? Steering + 1.0f : 1.0f) * handbrake);

	Transmission->Disengaged = false;
	if (Throttle <= 0.01f && Speed <= 1.0f)
		HoldStill = true;
	else if (Throttle > 0.01f || Speed > 2.0f)
		HoldStill = false;

	if (HoldStill) {
		WheelFrontLeft->FUN_0056e720(1.0f);
		WheelBackLeft->FUN_0056e720(1.0f);
		if (WheelFrontRight)
			WheelFrontRight->FUN_0056e720(1.0f);
		if (WheelBackRight)
			WheelBackRight->FUN_0056e720(1.0f);
		if (WheelExtraLeft)
			WheelExtraLeft->FUN_0056e720(1.0f);
		if (WheelExtraRight)
			WheelExtraRight->FUN_0056e720(1.0f);
	}

	if (throttle > 0.95f && brakes > 0.95f
		&& (Transmission->CurrentGear == vehTransmission::GEAR_FIRST || Transmission->CurrentGear == vehTransmission::GEAR_REVERSE)) {
		if (Drivetrains[0].WheelCount == WheelCount) {
			Transmission->Disengaged = true;
			Transmission->FUN_005677e0(1);
		} else {
			int i;
			if (Freetrain) {
				for (i = 0; i < Freetrain->WheelCount; i++)
					Freetrain->Wheels[i]->FUN_0056e720(1.0f);
			}
			for (i = 0; i < Drivetrains[0].WheelCount; i++)
				Drivetrains[0].Wheels[i]->FUN_0056e720(0.0f);
		}
	}

	Engine->ThrottleInput = throttle;
	if (Engine->BoostTimer > 0.0f && (Brakes > 0.0f || Handbrake > 0.0f || Throttle <= 0.0f))
		Engine->StopBoost();
}

// 0x0056A760: 14 lines: operand order of the sums, and the alignment of a loop. An inline that adds to a matrix, used for only the
// first two matrices, gives the retail bytes, but nothing explains why only those two would use it.
// Round 7 (8 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 9: 4 variants: no change.
// 0x0056A760
void vehChassis::ApplyPush()
{
	if (BottomedOut() <= 0)
		return;

	const Vector3 &push = Collider->InertialCS->LastPush;
	Collider->Inst->Matrix.d.Add(push);
	if (Engine->EngineVisualMatrixPtr)
		Engine->EngineVisualMatrixPtr->d.Add(push);

	int i;
	for (i = 0; i < WheelCount; i++)
		Wheels[i].WheelMatrix.d.Add(push);
	for (i = 0; i < AxleCount; i++)
		Axles[i].AxleMatrix.d.Add(push);
	for (i = 0; i < SuspensionCount; i++)
		Suspensions[i].SuspensionMatrix.d.Add(push);
}
