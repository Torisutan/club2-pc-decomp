// aiRaceBrain::CanBlock, 10 variants. 17 lines of 127 differ: retail loads dx and dz and multiplies them by the members of direction,
// ours does it the other way round.
// 0x004BE6D0
bool aiRaceBrain::CanBlock(const Vector3 &position, const Vector3 &velocity, const Vector3 &otherPosition, const Vector3 &otherVelocity)
{
	float speed = velocity.Mag();
	float otherSpeed = otherVelocity.Mag();
	if (Random.frand() > BlockChance)
		return false;
	if (speed == 0.0f || otherSpeed < BlockMinSpeed)
		return false;
	float invSpeed = 1.0f / speed;
	if (velocity.Dot(otherVelocity) / otherSpeed * invSpeed < BlockMinCos)
		return false;
	if (otherSpeed * invSpeed < BlockMinSpeedRatio)
		return false;
	Vector2 direction(velocity.x, velocity.z);
	direction.Normalize();
	float dz = otherPosition.z - position.z;
	float dx = otherPosition.x - position.x;
	float distance = direction.x * dx + direction.y * dz;
	if (distance < 0.0f && distance > -BlockMaxDistance
		&& fabsf(direction.y * dx - direction.x * dz) < BlockMaxSide)
		return true;
	return false;
}
// aiRaceBrain::CanRam, 10 variants. 43 lines differ: as in CanBlock, and the order of the products with the side vector.
// With (float)fabs in place of fabsf for cosine 31 lines differ.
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
	float dx = otherPosition.x - position.x;
	float dz = otherPosition.z - position.z;
	float side = dx * direction.y - dz * direction.x;
	float distance = dx * direction.x + dz * direction.y;
	if (distance > RamMinDistance && distance < RamMaxDistance
		&& fabsf(side) > RamMinSide && fabsf(side) < RamMaxSide)
		return true;
	return false;
}
// aiRaceBrain::CanFishtail, 10 variants. 43 lines differ: as in CanBlock, and the order of the products with the side vector.
// With (float)fabs in place of fabsf for cosine 31 lines differ.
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
	float dx = otherPosition.x - position.x;
	float dz = otherPosition.z - position.z;
	float side = dx * direction.y - dz * direction.x;
	float distance = dx * direction.x + dz * direction.y;
	if (distance > FishtailMinDistance && distance < FishtailMaxDistance
		&& fabsf(side) > FishtailMinSide && fabsf(side) < FishtailMaxSide)
		return true;
	return false;
}
