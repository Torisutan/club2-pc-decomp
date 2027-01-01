// 10 variants. Only the order of the x87 loads differs. Closest: direction.y set before direction.x, then dz before dx: two instructions use eax, not ecx.
// Whether the other one is close to the way of the car: -1 before it, 1 behind it, 0 for neither.
// Round 11, 10 variants: 9 lines with offset.Dot(direction). Left: retail works out offset.y before offset.x, and loads offset.x first in the product.
// 0x004B2F70
int GetShootSide(const Vector3 &position, const Vector3 &velocity, const Vector3 &other, const Vector3 &otherVelocity)
{
	Vector2 direction(velocity.x, velocity.z);
	direction.Normalize();
	Vector2 offset(other.x - position.x, other.z - position.z);
	float ahead = offset.Dot(direction);
	if (fabsf(ahead) < 10.0f && fabsf(direction.y * offset.x - direction.x * offset.y) < 4.0f)
		return ahead < 0.0f ? 1 : -1;
	return 0;
}

// 10 variants. Retail stores Unknown02C after the shift of the random number, we store it before.
// Round 11, 10 variants (frand, a local for the number, other orders of Throttle, Unknown02C and Unknown378, either after Identity()): still 2 lines.
// 0x004B34B0
void aiBrain::Clear()
{
	ClearGoal();
	Line.Clear();
	Spheres.Clear();
	DistanceToPlayer = 0.0f;
	Spheres.Clear();
	WantsSST = false;
	WantsNitro = false;
	WantsPowerup = 0;
	WantsBurnout = false;
	Unknown375 = false;
	PowerupTime = 0.0f;
	Unknown376 = false;
	Unknown377 = false;
	Throttle = 1.0f;
	Unknown378 = irand() * (100.0f / 32768.0f);
	Unknown02C = false;
	LastMatrix.Identity();
	LastPosition.Zero();
	GoalNeeded = true;
	MaxSpeed = 250.0f * MPH;
	StateIndex = STATE_IDLE;
}

// Keeps the position inside of the way from one place to the next, a guess.
void FUN_004b70c0(Vector2 &position, const Vector2 &place, const Vector2 &way, float radius);

// 10 variants, 58 lines of 422 differ (134 before; SetFlat, Set for the centers and Scale(vn, 1 / length) helped), the frame is right.
// Same calls and calculations; the places on the stack differ, and vn.y and vp.y stay on the FP stack for the length (fst, ours fstp and fld).
// The position on the map.
inline void SetFlat(Vector2 &out, const Vector3 &v)
{
	out.x = v.x;
	out.y = v.z;
}

// Round 11, 8 variants: 54 lines. One local place for the two later radii gives the places of the first and the last copy; the two others are turned (+0x60,
// +0x90). up.Dot(un), Mag(x, y) and other orders changed nothing or made it worse.
// 0x004B3980
void aiBrain::FUN_004b3980()
{
	bool hasLast = false;
	bool hasNext = false;
	Vector2 center(0.0f, 0.0f);
	Vector2 nextCenter(0.0f, 0.0f);
	float lastRadius = 0.0f;
	float nextRadius = 0.0f;
	Vector2 vp(0.0f, 0.0f);
	Vector2 vn(0.0f, 0.0f);
	Vector2 up(0.0f, 0.0f);
	Vector2 un(0.0f, 0.0f);
	if (!Spheres.NumNext)
		return;

	aiSteerPlace place;
	center.Set(Spheres.Next[0].GetPlace().Center);
	float radius = Spheres.Next[0].GetPlace().RightRadius;
	if (Spheres.NumNext > 1) {
		nextCenter.Set(Spheres.Next[1].GetPlace().Center);
		vn.Subtract(nextCenter, center);
		hasNext = true;
		place = Spheres.Next[1].GetPlace();
		nextRadius = place.RightRadius;
		un.Scale(vn, 1.0f / vn.Mag());
	}
	if (Spheres.HasLast) {
		vp.Subtract(Spheres.Last.GetPlace().Center, center);
		hasLast = true;
		place = Spheres.Last.GetPlace();
		lastRadius = place.RightRadius;
		up.Scale(vp, 1.0f / vp.Mag());
	}

	Vector3 forward;
	forward.Scale(GetBackward(), -1.0f);
	forward.y = 0.0f;
	forward.Normalize();
	Vector3 position = GetPosition();
	position.y = 0.0f;

	bool back;
	if (un.Dot(up) > 0.8f) {
		back = true;
	} else {
		back = false;
		Line.FUN_004b77c0(position, forward, GetSpeed(), GetCar()->GetSim()->AIInfo->GetHandbrakeEarlyTime(), vp, up, lastRadius, Spheres.Last.Type,
			Spheres.Next[0].GetPlace(), Spheres.Next[0].Type, vn, un, nextRadius, Spheres.Next[1].Type, hasLast, hasNext, GetPosition().y, GetCar());
		Line.Valid = true;
		Line.FUN_004b5610();
	}

	float speed = Goal.Speed;
	if (!back && Line.FUN_004b71d0()) {
		Line.GetGoal(Goal);
	} else if (hasLast && hasNext) {
		float cosine = -(un.Dot(up) / (up.Mag() * un.Mag()));
		if (cosine > 0.8f) {
			Line.FUN_004b73f0();
			Line.GetGoal(Goal);
		} else if (cosine < -0.8f) {
			Goal.Position.Set(center.x, 0.0f, center.y);
			Goal.Direction.Set(un.x, 0.0f, un.y);
		} else {
			Line.FUN_004b74e0();
			Line.GetGoal(Goal);
		}
	} else if (hasLast) {
		Vector2 target;
		SetFlat(target, GetPosition());
		FUN_004b70c0(target, center, vp, radius - 1.5f);
		Goal.Position.Set(target.x, 0.0f, target.y);
		Vector3 direction;
		direction.Subtract(GetPosition(), Goal.Position);
		direction.Normalize();
		Goal.Direction.Set(direction);
		Goal.Direction.Scale(0.45f);
	} else if (hasNext) {
		Vector2 target;
		SetFlat(target, GetPosition());
		FUN_004b70c0(target, center, vn, radius - 1.5f);
		Goal.Position.Set(target.x, 0.0f, target.y);
		Goal.Direction.Subtract(Vector3(nextCenter.x, 0.0f, nextCenter.y), Goal.Position);
		Goal.Direction.Normalize();
		Goal.Direction.Scale(0.45f);
	} else {
		Goal.Position.Set(center.x, 0.0f, center.y);
		Vector3 direction;
		direction.Subtract(GetPosition(), Goal.Position);
		direction.Normalize();
		Goal.Direction.Set(direction);
		Goal.Direction.Scale(0.45f);
	}
	Goal.Position.y = GetPosition().y;
	Goal.Direction.y = 0.0f;
	Goal.Speed = Min(speed, Goal.Speed);
}

// 10 variants: the same code; only the frame differs, 0xA0 bytes, ours 0x88: the copies of the places for the radii do not share a place on the stack with those for the centers.
// The names vp, vn, up and un are in the messages.
// Round 11, 10 variants: 64 lines, 6 without the numbers. One local place for the three radii and for FUN_004b77c0 gives the frame (0xA0) and the places of
// all locals. Left: retail does not initialise it, and the three copies are at +0x68, +0x80 and +0x98 in another order.
// 0x004B43B0
bool aiBrain::UpdateRaceLine()
{
	bool hasLast = false;
	bool hasNext = false;
	bool hasThird = false;
	Vector2 nextCenter(0.0f, 0.0f);
	float lastRadius = 0.0f;
	float nextRadius = 0.0f;
	float thirdRadius = 0.0f;
	Vector2 vp(0.0f, 0.0f);
	Vector2 vn(0.0f, 0.0f);
	Vector2 thirdWay(0.0f, 0.0f);
	Vector2 up(0.0f, 0.0f);
	Vector2 un(0.0f, 0.0f);
	Vector2 thirdDirection(0.0f, 0.0f);
	if (!Spheres.NumNext) {
		Displayf("none ahead");
		Line.Valid = false;
		return false;
	}

	aiSteerPlace place;
	Vector2 center = Spheres.Next[0].GetPlace().Center;
	SetMaxSpeed(Spheres.Next[0].GetSpeed());
	if (Spheres.NumNext > 1) {
		nextCenter = Spheres.Next[1].GetPlace().Center;
		vn.Subtract(nextCenter, center);
		hasNext = true;
		place = Spheres.Next[1].GetPlace();
		nextRadius = place.RightRadius;
		un.Set(vn);
		un.Normalize();
	}
	if (Spheres.HasLast) {
		vp.Subtract(Spheres.Last.GetPlace().Center, center);
		hasLast = true;
		place = Spheres.Last.GetPlace();
		lastRadius = place.RightRadius;
		up.Set(vp);
		up.Normalize();
	}
	if (Spheres.NumNext > 2) {
		thirdWay.Subtract(Spheres.Next[2].GetPlace().Center, nextCenter);
		hasThird = true;
		place = Spheres.Next[2].GetPlace();
		thirdRadius = place.RightRadius;
		thirdDirection.Set(thirdWay);
		thirdDirection.Normalize();
	}

	Vector3 forward;
	forward.Scale(GetBackward(), -1.0f);
	forward.y = 0.0f;
	forward.Normalize();
	Vector3 position = GetPosition();
	position.y = 0.0f;

	if (un.Dot(up) > 0.8f) {
		vp.Print("vp");
		vn.Print("vn");
		up.Print("up");
		un.Print("un");
		Line.Valid = false;
		return false;
	}

	if (Goal.Speed < 0.0f)
		Goal.Speed = 250.0f * MPH;
	float speed = Goal.Speed;
	place = Spheres.Next[0].GetPlace();
	Line.FUN_004b77c0(position, forward, GetSpeed(), GetCar()->GetSim()->AIInfo->GetHandbrakeEarlyTime(), vp, up, lastRadius, Spheres.Last.Type,
		place, Spheres.Next[0].Type, vn, un, nextRadius, Spheres.Next[1].Type, hasLast, hasNext, GetPosition().y, GetCar());
	Line.Valid = true;
	if (hasThird)
		Line.FUN_004b5300(thirdWay, thirdDirection, thirdRadius, Spheres.Next[2].Type);
	Line.FUN_004b5610();
	if (hasLast && hasNext) {
		Line.FUN_004b99e0();
		Line.GetGoal(Goal);
		Goal.Position.y = GetPosition().y;
		Goal.Direction.y = 0.0f;
	} else {
		FUN_004b3980();
	}
	Goal.Speed = Min(speed, Goal.Speed);
	Goal.Speed = Min(Goal.Speed, MaxSpeed);
	Goal.Unknown24 = true;
	return true;
}
