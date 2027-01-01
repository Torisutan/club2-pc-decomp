// aiRaceBrain::CanRam, 28 variants, 14 lines differ: only the place of the shared "return false": retail has it right after the first test of
// cosine, ours at the end. Round 9: the differences written out in both products instead of dx and dz (as in CanBlock) brought it from 31
// to 14; the tests nested, split or turned round: no better.
// 0x004BE8D0
bool aiRaceBrain::CanRam(const Vector3 &position, const Vector3 &velocity, const Vector3 &otherPosition, const Vector3 &otherVelocity, bool always)
{
	if (!always) {
		if (RACESTATE->GetTime() - LastRamTime < RamDelay)
			return false;
		if (Random.frand() > RamChance)
			return false;
	}
	float speed = velocity.Mag();
	float otherSpeed = otherVelocity.Mag();
	if (speed == 0.0f || otherSpeed < RamMinSpeed)
		return false;
	float invSpeed = 1.0f / speed;
	float cosine = (float)fabs(velocity.Dot(otherVelocity) / otherSpeed * invSpeed);
	float sideX = -otherVelocity.z;
	float sideZ = otherVelocity.x;
	if (sideX * position.x + sideZ * position.z - (sideX * otherPosition.x + sideZ * otherPosition.z) < 0.0f) {
		sideX = -sideX;
		sideZ = -sideZ;
	}
	if (sideX * velocity.x + sideZ * velocity.z < 0.0f) {
		if (cosine < RamMinCosTowards || cosine < RamMinCos)
			return false;
	} else if (cosine < RamMinCos) {
		return false;
	}
	float ratio = invSpeed * otherSpeed;
	if (ratio > RamMaxSpeedRatio || ratio < RamMinSpeedRatio)
		return false;
	Vector2 direction(velocity.x, velocity.z);
	direction.Normalize();
	float side = (otherPosition.x - position.x) * direction.y - (otherPosition.z - position.z) * direction.x;
	float distance = (otherPosition.x - position.x) * direction.x + (otherPosition.z - position.z) * direction.y;
	if (distance > RamMinDistance && distance < RamMaxDistance
		&& fabsf(side) > RamMinSide && fabsf(side) < RamMaxSide)
		return true;
	return false;
}
// aiRaceBrain::CanFishtail: the same function and the same 14 lines as CanRam.
// 0x004BEBB0
bool aiRaceBrain::CanFishtail(const Vector3 &position, const Vector3 &velocity, const Vector3 &otherPosition, const Vector3 &otherVelocity,
	bool random)
{
	float speed = velocity.Mag();
	float otherSpeed = otherVelocity.Mag();
	if (random && Random.frand() > FishtailChance)
		return false;
	if (speed == 0.0f || otherSpeed < FishtailMinSpeed)
		return false;
	float invSpeed = 1.0f / speed;
	float cosine = (float)fabs(velocity.Dot(otherVelocity) / otherSpeed * invSpeed);
	float sideX = -otherVelocity.z;
	float sideZ = otherVelocity.x;
	if (sideX * position.x + sideZ * position.z - (sideX * otherPosition.x + sideZ * otherPosition.z) < 0.0f) {
		sideX = -sideX;
		sideZ = -sideZ;
	}
	if (sideX * velocity.x + sideZ * velocity.z < 0.0f) {
		if (cosine < FishtailMinCosTowards || cosine < FishtailMinCos)
			return false;
	} else if (cosine < FishtailMinCos) {
		return false;
	}
	float ratio = invSpeed * otherSpeed;
	if (ratio > FishtailMaxSpeedRatio || ratio < FishtailMinSpeedRatio)
		return false;
	Vector2 direction(velocity.x, velocity.z);
	direction.Normalize();
	float side = (otherPosition.x - position.x) * direction.y - (otherPosition.z - position.z) * direction.x;
	float distance = (otherPosition.x - position.x) * direction.x + (otherPosition.z - position.z) * direction.y;
	if (distance > FishtailMinDistance && distance < FishtailMaxDistance
		&& fabsf(side) > FishtailMinSide && fabsf(side) < FishtailMaxSide)
		return true;
	return false;
}
