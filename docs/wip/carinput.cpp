// FUN_004bbd10, 10 variants. 41 lines of 289 differ: the order of the squares in the first length, and in the two loops retail loads the
// parts of a and b before t. It leaves both t and t2 on the x87 stack until the end of each loop.
inline void GetCurvePoint(const Vector3 &a, const Vector3 &b, float t, Vector3 &point)
{
	float t2 = t * t;
	point.x = (a.x * t + b.x) * t2;
	point.y = (a.y * t + b.y) * t2 + 0.5f;
	point.z = (a.z * t + b.z) * t2;
}

inline void GetCurveDirection(const Vector3 &a, const Vector3 &b, float t, Vector3 &direction)
{
	float t2 = t * t;
	direction.x = a.x * t2 * 3.0f + b.x * t * 2.0f;
	direction.y = a.y * t2 * 3.0f + b.y * t * 2.0f;
	direction.z = a.z * t2 * 3.0f + b.z * t * 2.0f;
}

// Round 10: both inlines written out in the loops, with members or with Set: 54 lines; t as a reference: no change.
// 0x004BBD10
void FUN_004bbd10(const Vector3 &from, const Vector3 &to, const Vector3 &direction, Vector3 &firstDirection, Vector3 *left, Vector3 *right)
{
	Vector3 tangent(0.0f, 0.0f, 0.0f);
	Vector3 way(to);
	way.Subtract(from);
	float length = way.Mag();
	if (length > 1.0f) {
		tangent = direction;
		way.InvScale(length);
		float t = 0.02f * length;
		tangent.Scale((t * expf(-t) * 2.71828f + 0.25f) * length * 1.25f);
	}
	Vector3 a;
	a.Scale(way, -2.0f * length);
	a.Add(tangent, a);
	Vector3 b;
	length *= 3.0f;
	b.Scale(way, length);
	b.Subtract(tangent);
	firstDirection.x = (a.x * 0.01f + b.x) * 0.0001f;
	firstDirection.y = (a.y * 0.01f + b.y) * 0.0001f;
	firstDirection.z = (a.z * 0.01f + b.z) * 0.0001f;
	float mag2 = firstDirection.Mag2();
	if (mag2 > 1e-12f)
		firstDirection.Scale(mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f);
	if (left) {
		left[0].Set(0.0f, 0.5f, 0.0f);
		for (int i = 1; i < aiCarInput::NumPoints; i++) {
			GetCurvePoint(a, b, i * (1.0f / 11.0f), left[i]);
		}
	}
	if (right) {
		right[0] = firstDirection;
		for (int i = 1; i < aiCarInput::NumPoints; i++) {
			GetCurveDirection(a, b, i * (1.0f / 11.0f), right[i]);
			right[i].Normalize();
		}
	}
}
// aiCarInput::UpdateDriving, 10 variants. 78 lines of 628 differ: the order of the products of the velocity, of the sums where the
// position is added to Points, and the choice of the rate of the brakes.
inline float AddSpeed2(float speed, float speed2)
{
	return speed * speed + speed2;
}

// Towards the goal with one speed upwards and with another one downwards.
inline bool Approach(float &value, float goal, float upRate, float downRate, float seconds)
{
	return Approach(value, goal, value < goal ? upRate : downRate, seconds);
}

// Round 9: Length2()/DotProduct() in places: 74 lines.
// Round 11, 7 variants: 62 lines. The speed after Points[0] = position solved the length of the velocity. Left: in velocity.Dot(matrix.c) retail takes
// y, z, x (DotProduct() gives no change); the scale stays on the x87 stack after direction.z; the rate of the brakes: retail has mov eax, On; jnp; mov eax, Off,
// ours goes through a stack slot with ?:, with an if on a local and with an inline that takes both rates. A Vector3 for the whole direction: 156 lines.
// 0x004BC270
void aiCarInput::UpdateDriving()
{
	const carAIInfo *info = CarSim->AIInfo;
	const Matrix34 &matrix = CarSim->Collider->GetMatrix();
	const Vector3 &position = matrix.d;
	const Vector3 &goal = Goal.Position;
	Vector3 velocity(position);
	velocity.Subtract(CarSim->Collider->LastMatrix.d);
	velocity.Scale(datTimeManager::GetInvSeconds());
	Points[0] = position;
	float speed = velocity.Mag();
	for (int i = 1; i < NumPoints; i++)
		Points[i] = goal;
	Vector3 direction;
	direction.x = goal.x - position.x;
	float up = goal.y - position.y;
	direction.z = goal.z - position.z;
	float distance = sqrtf(direction.x * direction.x + up * up + direction.z * direction.z);
	if (distance > 0.000001f) {
		float scale = 1.0f / distance;
		direction.x *= scale;
		direction.z *= scale;
		up *= scale;
	}

	float brakes = 0.0f;
	float handbrake = 0.0f;
	float steering = 0.0f;
	float throttle = 0.0f;
	short oldGear = Gear;
	short gear = oldGear;
	if (distance < 1.0f) {
		brakes = 1.0f;
		if (speed < 8.9408f)
			gear = 1;
	} else if (CanReach(goal) && ReverseTime > 0.666f) {
		TurnRadiusScale = 1.0f;
		if (oldGear < 2) {
			gear = 2;
			GearTime = 0.0f;
		} else {
			GearTime += datTimeManager::GetSeconds();
		}
		if (velocity.Dot(matrix.c) > 0.89408f) {
			brakes = 1.0f;
		} else {
			FUN_004bbd10(position, goal, Goal.Direction, direction, Points, 0);
			for (int i = 0; i < NumPoints; i++)
				Points[i].Add(position);
			float side = Clamp(-(direction.z * matrix.c.x - direction.x * matrix.c.z), -1.0f, 1.0f);
			steering = ::GetSteering(info, HandbrakeAllowed, speed, asinf(side), MaxSteering);
			float speedUp = AddSpeed2(Goal.Speed, SpeedUpScale * distance * 0.89408f);
			float slowDown = AddSpeed2(Goal.Speed, SlowDownScale * distance * 0.89408f);
			if (speed * speed > slowDown) {
				if (slowDown <= 0.0f)
					brakes = 1.0f;
				else
				{
					brakes = (speed - sqrtf(slowDown)) * 0.2f;
					if (brakes < 0.0f)
						brakes = 0.0f;
					else if (brakes > 1.0f)
						brakes = 1.0f;
				}
			} else if (speed * speed < speedUp && GearTime > 0.0f) {
				if (speedUp <= 0.0f || Goal.Speed > 24.5872f)
					throttle = 1.0f;
				else
				{
					throttle = (sqrtf(speedUp) - speed) * 0.666f;
					if (throttle < 0.0f)
						throttle = 0.0f;
					else if (throttle > 1.0f)
						throttle = 1.0f;
				}
			}
			bool isFast = speed > 31.2928f;
			bool isFar = Goal.Unknown34 > 10.0f;
			bool isAcross = fabsf(Car->GetBackward().Dot(Goal.Unknown28)) < 0.91f;
			Vector3 right(Goal.Unknown28.z, 0.0f, -Goal.Unknown28.x);
			bool isSame = SameSign(steering, -right.DotProduct(Car->GetBackward()));
			if (!Car->GetSim()->IsBike() && isFast && isFar && isAcross && isSame && fabsf(steering) > 0.1f) {
				handbrake = 1.0f;
				steering = info->HandbrakeSteerMultiplier * steering;
			}
		}
	} else {
		TurnRadiusScale = ReverseRadiusScale;
		if (velocity.Dot(matrix.c) > -0.44704f) {
			steering = ::GetSteering(info, HandbrakeAllowed, speed, asinf(Clamp(direction.z * matrix.c.x - direction.x * matrix.c.z, -1.0f, 1.0f)), MaxSteering);
			if (oldGear > 0) {
				gear = 0;
				GearTime = 0.0f;
				ReverseTime = 0.0f;
			} else {
				GearTime += datTimeManager::GetSeconds();
				ReverseTime += datTimeManager::GetSeconds();
			}
			if (GearTime > 0.0f)
				throttle = 0.5f;
		} else {
			steering = ::GetSteering(info, HandbrakeAllowed, speed, asinf(Clamp(-(direction.z * matrix.c.x - direction.x * matrix.c.z), -1.0f, 1.0f)), MaxSteering);
			if (oldGear > 1) {
				gear = 1;
				GearTime = 0.0f;
			}
			brakes = 1.0f;
		}
	}

	float seconds = datTimeManager::GetSeconds();
	if ((Steering - steering) * Steering < 0.0f)
		Approach(Steering, steering, SteeringBackRate, seconds);
	else
		Approach(Steering, steering, SteeringRate, seconds);
	if (HitAmount > 0.1f)
		Approach(Steering, 0.0f, 5.0f, seconds);
	if (HitAmount > 0.5f)
		CarSim->Aero->Scale = HitAeroScale;
	Approach(Brakes, brakes, BrakesOnRate, BrakesOffRate, seconds);
	if (Handbrake != handbrake)
		Approach(Handbrake, handbrake, HandbrakeRate, seconds);
	if (Throttle != throttle)
		Approach(Throttle, throttle, ThrottleRate, seconds);
	Gear = gear;
}
