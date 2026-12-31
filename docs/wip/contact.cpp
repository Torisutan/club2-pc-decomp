// phContact::GetForce: registers and the order of the comparison differ. How the result is returned is not settled.
#include "ph/contact.h"

// 0x005900A0
Vector3 phContact::GetForce(const Vector3 *extra) const
{
	Vector3 move;
	move.Scale(Normal, Unknown58);
	move.Add(Unknown5C);
	if (extra)
		move.Subtract(*extra);
	move.Scale(Spring);
	if ((Unknown58 + 1.0f) * 0.0001f * Spring >= -move.Dot(Normal))
		return Vector3(move.x, move.y, move.z);
	return Vector3(ORIGIN.x, ORIGIN.y, ORIGIN.z);
}
