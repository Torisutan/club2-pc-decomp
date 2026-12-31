// Names: see aero.h.
#include "aero.h"
#include "chassis.h"
#include "data/parser.h"

// 0x005713D0
vehAero::vehAero()
{
	CarSim = 0;
	AngCDamp.Set(3.0f, 2.0f, 1.0f);
	AngVelDamp.Set(0.0f, 0.0f, 0.0f);
	AngVel2Damp.Set(0.3f, 0.2f, 0.1f);
	Drag = 0.4f;
	Down = 1.2f;
	EnableAero = 1;
	Scale = 1.0f;
}

// 0x00570F00
vehAero::~vehAero()
{
}

// 0x004E5470
void vehAero::Init(vehChassis *carSim)
{
	CarSim = carSim;
}

// 0x00570EF0
void vehAero::Reset()
{
	Scale = 1.0f;
}

// Our name.
// 0x00570F10
float GetSign(float value)
{
	if (value < 0.0f)
		return -1.0f;
	if (value > 0.0f)
		return 1.0f;
	return 0.0f;
}

// 0x00571350
void vehAero::FileIO(datParser &parser)
{
	parser.AddValue("AngCDamp", &AngCDamp);
	parser.AddValue("AngVelDamp", &AngVelDamp);
	parser.AddValue("AngVel2Damp", &AngVel2Damp);
	parser.AddValue("Drag", &Drag);
	parser.AddValue("Down", &Down);
}
