#include "ph/intersection.h"

// 0x005D2660
void phIntersection::Set(const Vector3 &position, const Vector3 &normal, float distance, float depth, int index, bool isFront, unsigned short part)
{
	Position.Set(position);
	Normal.Set(normal);
	Distance = distance;
	Depth = depth;
	Index = index;
	IsFront = isFront;
	Part = part;
}
