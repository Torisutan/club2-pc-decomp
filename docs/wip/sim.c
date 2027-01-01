// Not exact: vehSim::UpdateInstMatrix (0x005750D0) and vehSim::SetInstMatrix (0x005751A0), the end of src/age/vehicle/sim.c.
// Only the order of the three products in one or two components of Dot3x3 differs (8 lines each). Reordering terms or
// operands, other argument orders and a one-argument Dot3x3 do not help.
#include "vehicle/sim.h"

// Moves the instance to where the inertial coordinate system is. Our name.
// Round 7 (8 variants): Transform3x3 gives the same 8 lines.
// Round 8: of 60 forms of the product only a function with the parameters (out, in, matrix), or a method of Matrix34 with (out, in), is
// exact. Dot3x3, Transform3x3 and DotProduct in them leave the same 8 lines. No other function wants that form, so it is not in src/.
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
