#ifndef VEHICLE_TRANSMISSION_H
#define VEHICLE_TRANSMISSION_H

// Only the members that vehDrivetrain uses. Their names are ours.
class vehTransmission {
public:
	float GetRatio() const { return IsAutomatic ? AutoRatios[CurrentGear] : ManualRatios[CurrentGear]; }

	char Unknown00[0x14];
	int IsAutomatic;
	int CurrentGear;
	float ManualRatios[10];
	float AutoRatios[10];
	char Unknown6C[0x7C];
	bool Disengaged;
};

#endif
