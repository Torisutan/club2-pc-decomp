// mcForceFieldManager::GetActiveForceField at 0x00477B20, belongs at the end of src/mcbanger/forcefield.cpp.
// Not exact: retail restores edi before it writes UnknownFC, this code after it. Everything else is the same.
#include "mcbanger/forcefield.h"
#include "core/output.h"
#include "ph/level.h"

// 2 lines: retail has pop edi before the store of UnknownFC. 8 variants: no change.
// 0x00477B20
mcForceField *mcForceFieldManager::GetActiveForceField(const Vector3 &position, bool unknownFC, float forceCoef, float minForceRadius, float minRadius,
	float maxRadius)
{
	mcForceField *field = GetFree();
	if (field) {
		Matrix34 matrix;
		matrix.Set(M34_IDENTITY);
		matrix.d.Set(position);
		field->Matrix.Set(matrix);
		if (PHLEVEL->AddStaticObject(field, false) != phInst::NoLevelIndex) {
			phBoundForceField &bound = field->Field;
			bound.ForceType = 1;
			bound.SetPosition(position);
			bound.ForceCoef = forceCoef;
			float start = minRadius > 0.0f ? minRadius : 1.0f;
			float stop = maxRadius > 0.0f ? maxRadius : 20.0f;
			Displayf("minRadius %f, maxRadius %f", start, stop);
			bound.Grow(start, stop, 160.0f);
			if (minForceRadius > 0.0f)
				bound.MinForceRadius = minForceRadius;
			bound.Start(1.0f);
			field->UnknownFC = unknownFC;
		} else {
			Warningf("mcForceFieldManager::GetActiveForceField couldn't add forcefield to physics level.");
			return 0;
		}
	}
	return field;
}
