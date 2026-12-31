// Not exact: vehSim::UpdateInstMatrix (0x005750D0) and vehSim::SetInstMatrix (0x005751A0), the end of src/age/vehicle/sim.c.
// Only the order of the three products in one or two components of Dot3x3 differs (8 lines each). Reordering terms or
// operands, other argument orders and a one-argument Dot3x3 do not help.
#include "vehicle/sim.h"

// Moves the instance to where the inertial coordinate system is. Our name.
// 0x005750D0
void vehSim::UpdateInstMatrix()
{
	phInertialCS *ics = GetICS();
	if (ics) {
		Vector3 offset;
		offset.Dot3x3(ModelOffset, ics->Matrix);
		GetInst()->Matrix.Set(ics->Matrix);
		GetInst()->Matrix.d.Add(offset);
	}
}

// Moves the instance to matrix, and the inertial coordinate system with it. Our name.
// 0x005751A0
void vehSim::SetInstMatrix(const Matrix34 &matrix)
{
	phInertialCS *ics = GetICS();
	if (ics) {
		GetInst()->Matrix.Set(matrix);
		Vector3 offset;
		offset.Dot3x3(ModelOffset, matrix);
		Matrix34 center;
		center.Set(matrix);
		center.d.Subtract(offset);
		ics->SetMatrix(center);
	}
}
