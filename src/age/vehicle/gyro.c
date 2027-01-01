// Names: see gyro.h.
#include "gyro.h"
#include "sim.h"
#include "data/parser.h"

// 0x005706E0
vehGyro::vehGyro()
{
	Flags = 0;
	CarSim = 0;
	Drivetrain = 0;
	Turn = 0.0f;
	Drift = 0.0f;
	Yaw = 0.0f;
	Pitch = 0.0f;
	Roll = 0.0f;
	Lean = 0.0f;
	Spin180 = 0.0f;
	Wheelie = 0.0f;
	Reverse180 = 0.0f;
	PitchSign = 0;
	RollSign = 0;
}

// 0x00570720
vehGyro::~vehGyro()
{
}

// 0x00570730
void vehGyro::Init(vehSim *carSim, const char *name)
{
	CarSim = carSim;
	Drivetrain = CarSim->Drivetrains;
	SetName(name);
	Unknown08 |= 1;
	Load();
	Flags |= FLAG_LEAN | FLAG_DRIFT | FLAG_SPIN | FLAG_1;
}

// 0x00570880
void vehGyro::FUN_00570880(const Vector3 &torque, const Vector3 &arm, const Vector3 &axis)
{
	phInertialCS *inertialCS = CarSim->GetICS();
	Vector3 v;
	v.Cross(torque, arm);
	v.Scale(-(inertialCS->InvAngInertia.DotProduct(axis) * inertialCS->GetMass()));
	inertialCS->AddForce(v);
	v.Set(torque);
	v.Multiply(CarSim->Unknown48);
	inertialCS->AddTorque(v);
}

// 0x005C3560
void vehGyro::AfterLoad()
{
}

// 0x00570770
void vehGyro::Reset()
{
	Flags |= FLAG_LEAN | FLAG_DRIFT | FLAG_SPIN | FLAG_1;
	PitchSign = 0;
	RollSign = 0;
}

// 0x00570790
void vehGyro::FUN_00570790(const Vector3 &torque, const Vector3 &arm, float scale)
{
	phInertialCS *inertialCS = CarSim->GetICS();
	Vector3 v;
	v.Cross(torque, arm);
	v.Scale(-(inertialCS->GetMass() * scale));
	inertialCS->AddForce(v);
	v.Set(torque);
	v.Multiply(CarSim->Unknown48);
	inertialCS->AddTorque(v);
}

// 0x00570CD0
void vehGyro::FileIO(datParser &parser)
{
	parser.AddValue("Turn", &Turn);
	parser.AddValue("Drift", &Drift);
	parser.AddValue("Spin180", &Spin180);
	parser.AddValue("Reverse180", &Reverse180);
	parser.AddValue("Yaw", &Yaw);
	parser.AddValue("Pitch", &Pitch);
	parser.AddValue("Roll", &Roll);
	parser.AddValue("Lean", &Lean);
	parser.AddValue("Wheelie", &Wheelie);
}
