// Not exact: functions of src/mcgame/carsim.c. Not written yet: Update 0x004D2AD0, 0x004D2CC0, 0x004D2D00, UpdateInputs 0x004D32C0 and
// 0x004D3F50 (the last three with the options at 0x006C3898).
#include "mcgame/carsim.h"
#include "core/new.h"
#include "data/parser.h"
#include "ph/archetype.h"
#include "ph/bound.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/mathutil.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"

// A probe for the ground under a car. Our name.
static inline void SetGroundProbe(phSegment &segment, const Vector3 &position)
{
	segment.StartPos = position;
	segment.StartPos.y += 1.0f;
	segment.EndPos = position;
	segment.EndPos.y -= 3.0f;
	segment.Flag = 0;
}

// 0x004D2640: the same steps, but the ends of the probe are stored and read in another order.
// 0x004D2640
void vehCarSim::StandUp()
{
	Matrix34 matrix;
	matrix.Set(GetICS()->Matrix);

	phSegment segment;
	phIntersection intersection;
	SetGroundProbe(segment, matrix.d);
	if (PHLEVEL->TestSegment(&segment, &intersection, GetInst(), 0x10001)) {
		matrix.b.Set(intersection.Normal);
		matrix.d.Set(intersection.Position);
	} else
		matrix.b.Set(YAXIS);
	matrix.a.Cross(matrix.b, matrix.c);
	matrix.a.Normalize();
	matrix.c.Cross(matrix.a, matrix.b);
	matrix.d.Subtract(ModelOffset);

	GetICS()->Matrix.Set(matrix);
	GetICS()->SetVelocity(ORIGIN);
	GetICS()->SetAngVelocity(ORIGIN);
	if (Transmission->CurrentGear < vehTransmission::GEAR_FIRST)
		Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
}

// 0x004D3090: as above.
// 0x004D3090
void vehCarSim::PlaceOnGround()
{
	phSegment segment;
	phIntersection intersection;
	SetGroundProbe(segment, ResetPosition);
	if (PHLEVEL->TestSegment(&segment, &intersection, GetInst(), 0x10001)) {
		Vector3 position;
		position.Set(intersection.Position);
		Matrix34 matrix;
		matrix.Identity();
		matrix.c.RotateY(ResetRotation.y);
		matrix.b.Set(intersection.Normal);
		matrix.a.Cross(matrix.b, matrix.c);
		matrix.a.Normalize();
		matrix.c.Cross(matrix.a, matrix.b);
		matrix.c.Normalize();
		Vector3 rotation;
		rotation = matrix.GetEulers("zxy");
		SetResetPosition(position);
		SetResetRotation(rotation);
	}
}
