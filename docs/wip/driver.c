// Not exact: functions of src/age/vehicle/driver.c.
#include "vehicle/driver.h"
#include "vehicle/sim.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "vector/mathutil.h"

// 8 lines: the operands of one product of the dot product for slide.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x0056B060
void vehDriver::Update()
{
	Vector3 velocity;
	DriverMatrix.d.Dot(DriverPivot.d, *BodyMatrix);
	InertialCS->GetLocalFilteredVelocity(DriverMatrix.d, velocity);
	Acceleration.Subtract(velocity, Velocity);
	Acceleration.Scale(datTimeManager::GetInvSeconds());
	Velocity = velocity;

	float lift = -(Velocity.Dot(InertialCS->Matrix.b) * LiftVel) - InertialCS->Matrix.b.Dot(Acceleration) * LiftAcc;
	lift = Clamp(lift, LiftMin, LiftMax);
	float slide = -(Velocity.Dot(InertialCS->Matrix.c) * SlideVel) - InertialCS->Matrix.c.Dot(Acceleration) * SlideAcc;
	slide = Clamp(slide, SlideMin, SlideMax);
	float lean = -(InertialCS->AngVelocity.Dot(InertialCS->Matrix.b) * LeanVel) - InertialCS->Matrix.a.Dot(Acceleration) * LeanAcc;
	lean = Clamp(lean, LeanMin, LeanMax);
	Pose.x = Filter * lift + (1.0f - Filter) * Pose.x;
	Pose.y = Filter * slide + (1.0f - Filter) * Pose.y;
	Pose.z = Filter * lean + (1.0f - Filter) * Pose.z;

	DriverPivot.b.y = Pose.x * InvBoundY + 1.0f;
	DriverPivot.c.y = Pose.x * InvBoundZ;
	DriverPivot.b.z = Pose.y * InvBoundY;
	DriverPivot.c.z = Pose.y * InvBoundZ + 1.0f;
	DriverPivot.b.x = Pose.z * InvBoundY;
	DriverPivot.c.x = Pose.z * InvBoundZ;
	DriverMatrix.a.Dot3x3(DriverPivot.a, *BodyMatrix);
	DriverMatrix.b.Dot3x3(DriverPivot.b, *BodyMatrix);
	DriverMatrix.c.Dot3x3(DriverPivot.c, *BodyMatrix);
}
