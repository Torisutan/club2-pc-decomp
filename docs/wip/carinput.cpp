// aiCarInput::Impact, 10 variants. 74 lines of 132 differ, all in the registers and in the order of the loads at the start.
// Another 7. With `const Vector3 &right = ...GetMatrix().a` most registers are right, but then behind is calculated from one load of the
// matrix, where retail loads it twice (78 lines).
// 0x004BBAA0
void aiCarInput::Impact(const phImpact *impact, const phInst *other)
{
	if (other && CarSim->Speed > 25.0f && other->Archetype && (other->Archetype->TypeFlags & 0x800)) {
		float behind = (other->Matrix.d.x - CarSim->GetICS()->Matrix.d.x) * CarSim->GetICS()->Matrix.c.x
			+ (other->Matrix.d.z - CarSim->GetICS()->Matrix.d.z) * CarSim->GetICS()->Matrix.c.z;
		float side = fabsf(CarSim->GetICS()->GetMatrix().a.FlatDot(impact->GetTotalImpulse(other)));
		if ((Car->GetSim()->IsBike() || behind > 1.0f) && side > 100.0f) {
			float rate = (Clamp((CarSim->Speed - 40.2336f) * 0.0248548f, 0.0f, 1.0f) + 1.0f) * HitRate;
			if (Car->GetSim()->IsBike())
				rate *= 5.0f;
			Approach(HitAmount, 1.0f, rate, datTimeManager::GetSeconds());
			if (Car->GetSim()->IsBike() && HitAmount > 0.5f) {
				Vector3 push = impact->GetTotalImpulse(other);
				if (Car->Driver)
					Car->Driver->Virtual2C(&push);
				Car->GetSim()->SetMode(vehCarSim::MODE_WIPEOUT);
				Car->GetDamage()->Unknown60 = Car->GetDamage()->WipeoutDelay;
			}
		}
	}
}
// aiCarInput::CanReach, 10 variants. 50 lines of 113 differ: retail loads both parts of the position first, keeps offset.x in memory, and
// copies the side vector before it is scaled by -side.
// 0x004BC0C0
bool aiCarInput::CanReach(const Vector3 &position)
{
	const Matrix34 &matrix = CarSim->Collider->GetMatrix();
	float radius = (CarSim->GetSpeed() * TurnRadiusPerSpeed + TurnRadius) * TurnRadiusScale;
	float axle = CarSim->WheelBackLeft->Center.z;
	float radius2 = radius * radius;
	float side = sqrtf(radius2 - axle * axle);
	Vector3 offset(position.x - matrix.d.x, 0.0f, position.z - matrix.d.z);
	Vector3 back;
	back.Scale(matrix.c, axle);
	offset.Subtract(back);
	if (offset.x * matrix.c.x + offset.z * matrix.c.z < 0.0f) {
		Vector3 right;
		right.Scale(matrix.a, side);
		Vector3 left(matrix.a);
		left.Scale(-side);
		return offset.FlatDist2(right) > radius2 && offset.FlatDist2(left) > radius2;
	}
	float reach = radius + side;
	return offset.x * offset.x + offset.z * offset.z > reach * reach;
}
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

// Round 9: Length2()/DotProduct() in places: 74 lines.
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
	float speed = velocity.Mag();
	Points[0] = position;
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
	Approach(Brakes, brakes, !(Brakes < brakes) ? BrakesOffRate : BrakesOnRate, seconds);
	if (Handbrake != handbrake)
		Approach(Handbrake, handbrake, HandbrakeRate, seconds);
	if (Throttle != throttle)
		Approach(Throttle, throttle, ThrottleRate, seconds);
	Gear = gear;
}
