#ifndef VEHICLE_CARSIM_H
#define VEHICLE_CARSIM_H

#include "vector/matrix34.h"

class phInst {
public:
	char Unknown00[0x10];
	Matrix34 Matrix;
};

class phCollider {
public:
	void *Unknown00;
	phInst *Inst;
};

class vehEngine;

class vehCarSim {
public:
	const Matrix34 &GetMatrix() const { return Collider->Inst->Matrix; }

	char Unknown00[0x14];
	vehEngine *Engine;
	char Unknown18[0x54];
	phCollider *Collider;
};

#endif
