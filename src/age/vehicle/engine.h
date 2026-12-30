#ifndef VEHICLE_ENGINE_H
#define VEHICLE_ENGINE_H

// Only the members that vehDrivetrain uses. Their names are ours.
class vehEngine {
public:
	char Unknown00[0x2C];
	float AngInertia;
	float MaxSpeed;
	float SpeedRate;
	float IdleSpeed;
	char Unknown3C[0x24];
	float Speed;
	char Unknown64[8];
	float Torque;
};

#endif
