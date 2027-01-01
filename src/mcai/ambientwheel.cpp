// All names are ours, and so is the name of the file.
#include "mcai/ambientvehicle.h"


// An inline function of ph/collider.h in the original: this is its first copy that was not expanded.
// 0x004F8680
void phInertialCS::ApplyForce(const Vector3 &force, const Vector3 &position, bool turn)
{
	Force.Add(force);
	if (turn == true) {
		Vector3 torque;
		torque.Subtract(position, Matrix.d);
		torque.Cross(force);
		Torque.Add(torque);
	}
}

// 0x004F8730
aiAmbientWheel::aiAmbientWheel()
{
	InertialCS = 0;
	Vehicle = 0;
	Compression = 0.0f;
	Stretch = 0.0f;
	IsSkidding = false;
	IsUnused = false;
}

// 0x004F8750
void aiAmbientWheel::Init(phInertialCS *inertialCS, aiAmbientVehicle *vehicle)
{
	InertialCS = inertialCS;
	Vehicle = vehicle;
	Compression = 0.0f;
	Stretch = 0.0f;
	IsSkidding = false;
	IsUnused = false;
}
