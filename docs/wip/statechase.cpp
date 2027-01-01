// aiStateChase::GetGoal, 16 variants. 16 lines of 247 differ: the order of the squares in the length of the velocity, and distance is
// loaded before the direction in the two sideways products.
// Another 2 after the class of the target was corrected: the same 16.
// Round 9, 12 more (Length, Set, copy constructor, order of the factors): no change.
// 0x004BAB20
bool aiStateChase::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	aiObstacle *target = Brain->GetTarget();
	if (!target)
		return false;
	Vector3 targetDirection;
	targetDirection = target->GetVelocity();
	float targetSpeed = targetDirection.Mag();
	if (targetSpeed < 1.0f)
		targetDirection = -target->GetObstacleMatrix().c;
	else
		targetDirection.Normalize();
	Vector3 offset;
	offset.Set(target->GetObstacleMatrix().d);
	offset.Subtract(Brain->GetPosition());
	Vector3 way;
	way.Normalize(offset);
	float across = targetDirection.x * way.x + targetDirection.z * way.z;
	bool comes = across < -0.1f;
	float distance = sqrtf(offset.x * offset.x + offset.z * offset.z);
	float stoppingDistance = GetStoppingDistance(targetSpeed);
	if (comes && distance < stoppingDistance) {
		position = target->GetObstacleMatrix().d;
		float share = Brain->GetSpeed() * 0.25f + targetSpeed;
		if (share > 0.1f)
			share = targetSpeed / share;
		float ahead = -(share * distance * across);
		position.Add(targetDirection * ahead);
		position.x += targetDirection.z * distance * 0.05f;
		position.z -= targetDirection.x * distance * 0.05f;
		float goalDistance = position.Dist(Brain->GetPosition());
		if (goalDistance < 50.0f)
			speed = (goalDistance + goalDistance) * 0.44704f;
		else
			speed = 100.0f * 0.44704f;
		direction = targetDirection;
	} else {
		direction = way;
		position = target->GetObstacleMatrix().d;
		speed = 250.0f * 0.44704f;
	}
	return true;
}
