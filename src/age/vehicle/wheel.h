#ifndef VEHICLE_WHEEL_H
#define VEHICLE_WHEEL_H

#include "data/base.h"
#include "vector/matrix34.h"

class vehCarSim;

// Both names are ours.
class vehWheelInertia {
public:
	void AddNormalLoad(float load);
};

// The names come from vehWheel in OpenMM2, code/midtown2/veh/vehwheel.h (GPL-3.0),
// whose members are in the same order (0x18 earlier here). Those after SuspensionExtent are ours.
class vehWheel : public datBase {
public:
	float GetVisualDispVert();
	void FUN_0056ede0(float torque, float *a, float *b, float *c);

	vehCarSim *CarSim;
	vehWheelInertia *Inertia;
	Matrix34 WheelMatrix;
	float TireDispLimitLat;
	float TireDispLimitLong;
	float TireDampCoefLat;
	float TireDampCoefLong;
	float TireDragCoefLat;
	float TireDragCoefLong;
	float SteeringLimit;
	float CamberLimit;
	float WobbleLimit;
	float BrakeCoef;
	float HandbrakeCoef;
	float SteeringOffset;
	float SuspensionLimit;
	float SuspensionExtent;
	char Unknown074[0xA0];
	Vector3 Center;
	char Unknown120[0x30];
	float BrakeTorque;
	char Unknown154[8];
	float SteeringAngle;
	float SuspensionDisp;
	float Unknown164;
	float SuspensionRate;
	char Unknown16C[0x14];
	float CamberAngle;
	char Unknown184[0xA];
	bool OnGround;
	char Unknown18F[0x11];
	float RollingTorque;
	float AngVelocity;
};

#endif
