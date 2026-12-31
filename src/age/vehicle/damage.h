#ifndef VEHICLE_DAMAGE_H
#define VEHICLE_DAMAGE_H

#include "data/fileio.h"

// What collisions do to a vehicle. The class name is from the exe, the member is our name.
class vehDamage : public parFileIO {
public:
	vehDamage();
	~vehDamage();

	virtual const char *GetDirName() { return "tune/vehicle"; }
	virtual const char *GetClassName() { return "vehDamage"; }
	virtual void Reset();
	virtual void Update() {}
	virtual void Virtual28(const void *, const void *) {}

	bool Enabled;                                        // +0x0C
};

#endif
