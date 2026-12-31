// Names: see driver.h.
#include "driver.h"
#include "sim.h"
#include "core/output.h"
#include "data/parser.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"

// 0x0056AF30
vehDriver::~vehDriver()
{
}

// 0x0056AF40
void vehDriver::Reset()
{
	Pose.x = 0.0f;
	Pose.y = 0.0f;
	Pose.z = 0.0f;
	Velocity.Zero();
	Acceleration.Zero();
}

// 0x0056AF80
void vehDriver::Init(vehSim *carSim, const char *name)
{
	InertialCS = carSim->GetICS();
	BodyMatrix = &carSim->GetMatrix();
	SetName(name);
	Unknown08 |= 1;
	Load();
	GetPivot(DriverPivot, name, "driver");
	Flags |= FLAG_ACTIVE;
	DriverMatrix.Dot(DriverPivot, *BodyMatrix);

	char boundName[64];
	formatf(boundName, sizeof(boundName), "%s_%s", name, "driver");
	phArchetype *archetype = phArchetypeMgr::GetInstance()->GetArchetype(boundName, true, 0, 1);
	if (archetype) {
		Vector3 min;
		min.Set(archetype->Bound->Min);
		InvBoundZ = 1.0f / min.z;
		InvBoundY = 1.0f / min.y;
	}
}

// 0x0056B470
void vehDriver::FileIO(datParser &parser)
{
	parser.AddValue("Filter", &Filter);
	parser.AddValue("LiftVel", &LiftVel);
	parser.AddValue("LiftAcc", &LiftAcc);
	parser.AddValue("LiftMin", &LiftMin);
	parser.AddValue("LiftMax", &LiftMax);
	parser.AddValue("SlideVel", &SlideVel);
	parser.AddValue("SlideAcc", &SlideAcc);
	parser.AddValue("SlideMin", &SlideMin);
	parser.AddValue("SlideMax", &SlideMax);
	parser.AddValue("LeanVel", &LeanVel);
	parser.AddValue("LeanAcc", &LeanAcc);
	parser.AddValue("LeanMin", &LeanMin);
	parser.AddValue("LeanMax", &LeanMax);
}

// 0x0056B5D0
vehDriver::vehDriver()
{
	Flags = 0;
	InertialCS = 0;
	BodyMatrix = 0;
	DriverPivot.Identity();
	DriverMatrix.Identity();
	Filter = 0.1f;
	LiftVel = 0.05f;
	LiftAcc = 0.002f;
	LiftMin = -0.1f;
	LiftMax = 0.15f;
	SlideVel = 0.001f;
	SlideAcc = 0.015f;
	SlideMin = -0.2f;
	SlideMax = 0.1f;
	LeanVel = 0.1f;
	LeanAcc = 0.001f;
	LeanMin = -0.15f;
	LeanMax = 0.15f;
	InvBoundZ = 1.0f;
	InvBoundY = 1.0f;
	Reset();
}
