// Not exact yet, from src/age/ph/boundbox.cpp.
#include "ph/boundbox.h"

// The x of both additions of Offset has its operands in the other order (10 variants).
// 0x005A8EB0
void phBoundBox::CalculateExtents()
{
	Max.Scale(Size, 0.5f);
	Min.Negate(Max);
	Radius = Max.Mag();
	Max.Add(Offset);
	Min.Add(Offset);
	Unknown3C = sqrtf(::Max(Max.Mag2(), Min.Mag2()));
	UpdateTolerance();
}

// As phBoundSphere(datResource &): one register in the reference, and the order of two instructions (6 variants). With a cast
// in place of PlaceReference only the register differs.
// 0x005AD850
phBoundBox::phBoundBox(datResource &resource) : phBoundPolygonal(resource)
{
	resource.PlaceReference(Material, MAKE_MAGIC('P', 'M', 'T', '0'));
	Edges = EdgeVertices;
	CalculateExtents();
}

// Same code, but retail keeps the distance in a slot of its own and we reuse the slot of the first argument (7 variants).
// The face with the smallest distance to the point.
// 0x005A83A0
int FindNearestFace(const Vector3 &point, const Vector3 &halfSize)
{
	float best = FLT_MAX;
	int face = -1;
	float distance = point.x - halfSize.x;
	if (distance < best) {
		best = distance;
		face = 0;
	}
	distance = point.x + halfSize.x;
	if (distance < best) {
		best = distance;
		face = 1;
	}
	distance = point.y - halfSize.y;
	if (distance < best) {
		best = distance;
		face = 2;
	}
	distance = point.y + halfSize.y;
	if (distance < best) {
		best = distance;
		face = 3;
	}
	distance = point.z - halfSize.z;
	if (distance < best) {
		best = distance;
		face = 4;
	}
	distance = point.z + halfSize.z;
	if (distance < best) {
		best = distance;
		face = 5;
	}
	return face;
}
