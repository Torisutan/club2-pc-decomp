// The rest of src/mcai/feedview.cpp.
#include "mcai/feedroadmanager.h"

#include <math.h>

#include "mcai/railnetwork.h"
#include "vector/matrix34.h"

extern float NearRadius;
extern float FarRadius;
extern float LeaveRadius;
extern float LookAheadTime;

// Not exact: Radius and radius are added in the other order (2 lines). 9 versions tried.
// Another 8 (sum named, in a method, radius as reference): no change.
// Round 9: 2 variants: no change.
// Round 11, 4 variants (range with +=, radius with +=, an inline with the sum as parameter): 16 lines or more.
// 0x00502E30
bool aiFeedView::IsOutside(int zone, const Vector2 &position, float radius)
{
	if (Zones[zone].Center.Dist2(position) > (Zones[zone].Radius + radius) * (Zones[zone].Radius + radius))
		return true;
	return false;
}

// Not exact: the second store of the first center comes before that of the radius in the exe. 10 versions tried.
// Another 17 (Set, member by member, Zero, a radius method, Vector2 centers): always these 2 lines.
// Round 11, about 30 (radius by reference, all orders of the stores in Set, Vector2 as parameter, ahead negated on its own): the same 2 lines.
// 0x00502C90
void aiFeedView::SetTrafficZones()
{
	float ahead = -(LookAheadTime * Speed);
	Zones[ZONE_NEAR].Set(0.0f, 0.0f, NearRadius);
	Zones[ZONE_FAR].Set(0.0f, ahead, FarRadius);
	Zones[ZONE_LEAVE].Set(0.0f, ahead, LeaveRadius);
}

// Not exact: 15 lines. The dot product written out with direction first and point.Set() brought it there from 38. Left: the exe adds x * x first in
// the length, and keeps part on the x87 stack where ours stores it. About 45 versions tried.
// 0x00502FB0
bool aiFeedView::Crosses(int zone, const Vector2 &from, const Vector2 &to)
{
	const Zone &circle = Zones[zone];
	Vector2 offset, direction;
	offset.Subtract(circle.Center, from);
	direction.Subtract(to, from);
	float part = (direction.x * offset.x + direction.y * offset.y) / direction.Mag2();
	if (fabsf(part) <= 1.0f) {
		Vector2 point;
		point.Set(from.x + direction.x * part, from.y + direction.y * part);
		if (point.Dist2(circle.Center) < circle.Radius * circle.Radius)
			return true;
	}
	return false;
}

// Exact here (1 version), and in src/ once SetTrafficZones is exact and above it: the registers that it leaves alone decide this one.
// 0x00503080
aiFeedView::aiFeedView()
{
	for (int i = 0; i < NumZones; i++)
		Zones[i].Radius = 0.0f;
	Speed = 0.0f;
	SetTrafficZones();
}
