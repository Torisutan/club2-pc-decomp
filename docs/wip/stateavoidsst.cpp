// The function of src/mcai/stateavoidsst.cpp that does not match yet, with the includes that it adds to that file.
#include "mcai/brain.h"
#include "mcai/railnetwork.h"

// 10 variants: only the end differs, where direction becomes -backward: retail loads backward.z as a float and keeps it for the
// negation, ours copies it as an integer.
// Out of the way of the one that comes from behind.
// 0x004C13E0
bool aiStateAvoidSST::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	if (First) {
		First = false;
		aiObstacle *target = Brain->GetTarget();
		if (!target)
			return false;
		const Vector3 &other = target->GetObstacleMatrix().d;
		const Vector3 &center = Brain->GetPosition();
		const Vector3 &velocity = Brain->GetVelocity();
		const Vector3 &backward = Brain->GetBackward();
		Vector3 side;
		side.x = backward.z;
		side.z = -backward.x;
		bool left = (other.x - center.x) * velocity.z - (other.z - center.z) * velocity.x < 0.0f;
		position.Set(center);
		position.x -= backward.x * 10.0f;
		position.y -= backward.y * 10.0f;
		position.z -= backward.z * 10.0f;
		if (left) {
			position.Set(position.x - side.x * 5.0f, position.y, position.z - side.z * 5.0f);
		} else {
			position.Set(position.x + side.x * 5.0f, position.y, position.z + side.z * 5.0f);
		}
		direction.Set(backward);
		direction.Negate();
		speed = 250.0f * 0.44704f;
	}
	return true;
}
