// Not exact: vehSim::SetInstMatrix (0x005751A0), the end of src/age/vehicle/sim.c. Only the order of the three products in two components of
// Dot3x3 differs (8 lines). Round 8: TransformVector of vector/transformpoint.h, which solved UpdateInstMatrix above it, leaves the same 8.
#include "vehicle/sim.h"

// Moves the instance to matrix, and the inertial coordinate system with it. Our name.
// Round 7 (9 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 8: about 100 forms of the product and its place, none below 8 lines.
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
