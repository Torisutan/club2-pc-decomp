// 10 variants. Only the order of the x87 loads differs. Closest: direction.y set before direction.x, then dz before dx: two instructions use eax, not ecx.
// Whether the other one is close to the way of the car: -1 before it, 1 behind it, 0 for neither.
// 0x004B2F70
int GetShootSide(const Vector3 &position, const Vector3 &velocity, const Vector3 &other, const Vector3 &otherVelocity)
{
	Vector2 direction(velocity.x, velocity.z);
	direction.Normalize();
	Vector2 offset(other.x - position.x, other.z - position.z);
	float ahead = direction.x * offset.x + direction.y * offset.y;
	if (fabsf(ahead) < 10.0f && fabsf(offset.x * direction.y - offset.y * direction.x) < 4.0f)
		return ahead < 0.0f ? 1 : -1;
	return 0;
}

// 10 variants. The dot product: retail loads the third term as Goal.x * c.x, we load c.x first. The rest is the same.
// 0x004B3030
int aiBrain::GetShootDirection(mcRacer *racer)
{
	mcCarPickups *pickups = GetCar()->Pickups;
	if (pickups->Powerup == mcCarPickups::NoPowerup || pickups->Active || PowerupTime < PowerupDelay)
		return 0;
	mcPowerUp *powerup = POWERUPMGR->PowerUps[pickups->Powerup];
	float chance = 0.05f;
	int side = GetShootSide(GetPosition(), GetVelocity(), racer->GetObstacleMatrix().d, racer->GetVelocity());
	if (!side || !powerup->Shootable)
		chance = 0.0f;
	else if (side < 0) {
		chance = 0.01f;
		if (PowerupDelay * 2.0f > PowerupTime)
			chance = 0.0f;
	}
	switch (powerup->Kind) {
	case mcPowerUpMgr::GO:
		if (side <= 0)
			chance = 0.0f;
		break;
	case mcPowerUpMgr::STEALTH:
	case mcPowerUpMgr::SHIELD:
	case mcPowerUpMgr::PULSE:
		chance = 0.05f;
		break;
	case mcPowerUpMgr::ICE:
	case mcPowerUpMgr::REVERSE_STEER:
		if (-GetBackward().Dot(Goal.Unknown28) > 0.98f) {
			chance = 0.0f;
			if (GetCar()->Input->Brakes >= 0.98f && powerup->Kind == mcPowerUpMgr::ICE)
				chance = 0.1f;
		}
		break;
	}
	if (chance > 0.0f && irand() * (1.0f / 32768.0f) < chance)
		return side;
	return 0;
}

// 10 variants. Retail stores Unknown02C after the shift of the random number, we store it before.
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

// 10 variants. With `Vector2 delta(last.x - previous.x, last.y - previous.y)` only the order of the last two stores into `to` differs.
// 0x004B35B0
void aiBrain::SkipPreRacePath()
{
	if (!PreRacePath || PreRacePath->NumPoints <= 1)
		return;
	Vector3 velocity;
	velocity.Set(0.0f, 0.0f, 0.0f);
	Vector2 last = PreRacePath->Points[PreRacePath->NumPoints - 1].Position;
	Vector2 previous = PreRacePath->Points[PreRacePath->NumPoints - 2].Position;
	Vector3 start(last.x, PLAYERMGR->GetPlayer(0)->GetCar()->Sim->ResetPosition.y + 1.0f, last.y);
	Vector3 end(last.x, -200.0f, last.y);
	phSegment segment;
	phIntersection intersection;
	segment.Set(start, end);
	float height = 0.0f;
	if (PHLEVEL->TestSegment(&segment, &intersection, 0, 0x10001))
		height = intersection.Position.y + 0.05f;
	Vector3 from;
	Vector3 to;
	from.Set(last.x, height, last.y);
	to.Set(last.x + (last.x - previous.x), height, last.y + (last.y - previous.y));
	Matrix34 matrix;
	matrix.LookAt(from, to);
	Teleport(matrix, velocity);
	Shortcut->FUN_004c11f0();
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

	center.Set(Spheres.Next[0].GetPlace().Center);
	float radius = Spheres.Next[0].GetPlace().RightRadius;
	if (Spheres.NumNext > 1) {
		nextCenter.Set(Spheres.Next[1].GetPlace().Center);
		vn.Subtract(nextCenter, center);
		hasNext = true;
		nextRadius = Spheres.Next[1].GetPlace().RightRadius;
		un.Scale(vn, 1.0f / vn.Mag());
	}
	if (Spheres.HasLast) {
		vp.Subtract(Spheres.Last.GetPlace().Center, center);
		hasLast = true;
		lastRadius = Spheres.Last.GetPlace().RightRadius;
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

	Vector2 center = Spheres.Next[0].GetPlace().Center;
	SetMaxSpeed(Spheres.Next[0].GetSpeed());
	if (Spheres.NumNext > 1) {
		nextCenter = Spheres.Next[1].GetPlace().Center;
		vn.Subtract(nextCenter, center);
		hasNext = true;
		nextRadius = Spheres.Next[1].GetPlace().RightRadius;
		un.Set(vn);
		un.Normalize();
	}
	if (Spheres.HasLast) {
		vp.Subtract(Spheres.Last.GetPlace().Center, center);
		hasLast = true;
		lastRadius = Spheres.Last.GetPlace().RightRadius;
		up.Set(vp);
		up.Normalize();
	}
	if (Spheres.NumNext > 2) {
		thirdWay.Subtract(Spheres.Next[2].GetPlace().Center, nextCenter);
		hasThird = true;
		thirdRadius = Spheres.Next[2].GetPlace().RightRadius;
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
	Line.FUN_004b77c0(position, forward, GetSpeed(), GetCar()->GetSim()->AIInfo->GetHandbrakeEarlyTime(), vp, up, lastRadius, Spheres.Last.Type,
		Spheres.Next[0].GetPlace(), Spheres.Next[0].Type, vn, un, nextRadius, Spheres.Next[1].Type, hasLast, hasNext, GetPosition().y, GetCar());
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
