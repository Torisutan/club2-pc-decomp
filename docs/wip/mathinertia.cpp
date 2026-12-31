// Not exact yet, from src/age/ph/mathinertia.cpp.

// 0x005D00A0: only the last line differs, retail keeps needed in memory and stores all three sums at the end. 10 variants.
void ComputeAngAcceleration(Vector3 &acceleration, float time, float invSeconds, const Quaternion &orient, const Vector3 &angVelocity,
	const Quaternion &goal)
{
	Quaternion turn;
	turn.Conjugate(orient);
	turn.Multiply(goal);
	Vector3 axis(turn.x, turn.y, turn.z);
	Vector3 direction;
	orient.Transform(axis, direction);
	direction.Normalize();
	float speed = angVelocity.Dot(direction);
	Vector3 side;
	side.SubtractScaled(angVelocity, direction, speed);
	side.Normalize();
	float sideAcceleration = -(side.Dot(angVelocity) * invSeconds);
	float needed = ComputeAcceleration(time, 0.0f, speed, turn.GetAngle(), 0.0f);
	acceleration.Set(direction * needed + side * sideAcceleration);
}

// An axis of a symmetric matrix that belongs to this eigenvalue.
// 0x005D0240: retail reloads y and z from memory for the length and the result, here they stay on the FPU stack. 9 variants.
Vector3 FUN_005d0240(const Vector3 &diagonal, float value, float xy, float xz, float yz)
{
	float invZ = 1.0f / (value - diagonal.z);
	float invY = 1.0f / (value - diagonal.y - invZ * yz * yz);
	float y = (invZ * xz * yz + xy) * invY;
	float z = (y * yz + xz) * invZ;
	float scale = 1.0f / sqrtf(z * z + y * y + 1.0f);
	return Vector3(scale, y * scale, z * scale);
}
