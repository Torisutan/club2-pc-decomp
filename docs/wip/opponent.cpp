// 20 variants, 8 lines differ: only the order of the two x factors in both FlatDot (GetBackward() at both places instead of a local brought
// it from 34 to 8). Member, free function, both orders, components as parameters: no change.
// 0x004B0A20
float aiOpponent::GetCornerSpeed(const Vector3 &direction)
{
	if (Brain->RaceLine < aiBrain::DefaultRaceLine) {
		// How straight it goes on: 1 if both turns are less than 15 degrees, a guess.
		float straight = (1.0f - FlatDot(Car->GetBackward(), direction)) * 0.508666f * ((1.0f + FlatDot(Goal.Direction, direction)) * 0.508666f);
		straight = Clamp(straight, 0.0f, 1.0f);
		if (straight > 0.999f)
			return MaxLinearSpeed * MPH;
		return ((MaxTurnSpeed - MinTurnSpeed) * straight + MinTurnSpeed) * MPH;
	}

	Vector3 flat = Car->GetBackward();
	flat.y = 0.0f;
	flat.Normalize();
	float cosine = Clamp(fabsf(FlatDot(flat, direction)), -0.99999f, 0.99999f);
	float speed = GetTurnSpeed(fabsf(18.0f / acosf(cosine)) * 0.187266f);
	speed = Min(speed, TOP_SPEED);

	float turnSpeed;
	if (Goal.Unknown1C > 0.0f) {
		float distance = Goal.Unknown1C;
		float radius = Goal.Unknown20;
		turnSpeed = FUN_004b09b0(radius, distance);
		turnSpeed = Min(turnSpeed, TOP_SPEED);
	} else {
		turnSpeed = TOP_SPEED;
	}
	return Min(speed, turnSpeed);
}

// 10 variants: the same code, but the stack frame is 0x54 bytes, ours 0x3C (the vectors of the inner block share places), and `this` is in ebp, ours in edi.
// Round 9, 20 more: 256 lines, 48 without the stack places; `this` is right now. In retail the vector target and the results of operator- and
// operator* have places of their own, ours share one. The move to the side as an inline function: frame 0x40, 175 lines, but 79 real ones.
// 0x004B0D80
void aiOpponent::Update()
{
	mcCar *car = Car;
	vehCarSim *sim = car->GetSim();
	if (sim->Mode != vehCarSim::MODE_DRIVE)
		return;

	if (RAILNETWORK->Router->Min.y - 10.0f > car->Matrix.d.y) {
		Displayf("aiOpponent fallen through world - resetting");
		Reset();
		return;
	}

	Velocity = sim->Collider->GetMatrix().d;
	Velocity.Subtract(sim->Collider->LastMatrix.d);
	Velocity.Scale(datTimeManager::GetInvSeconds());
	Speed = Velocity.Mag();
	Direction = sim->Collider->GetMatrix().c;
	Direction.Scale(-1.0f);
	Direction.y = 0.0f;
	Direction.RotateY(sim->Steering * (-PI / 4));
	Direction.Lerp(0.01f, Direction, Velocity);
	Direction.y = 0.0f;

	Stuck->Update();
	CountTeleports();
	RAILNETWORK->Obstacles->Update(this);

	if ((Brain->Type == aiBrain::TYPE_RACE || Brain->Type == aiBrain::TYPE_HOOKMAN) && Stuck->TakeTeleport()) {
		Respawn();
		return;
	}

	if (Stuck->Mode != aiCarStuck::MODE_NONE) {
		UpdateStuck();
	} else {
		UpdateBrain();
		Vector3 direction;
		if (Unknown60) {
			const Vector3 &position = car->Matrix.d;
			unsigned short roadIndex;
			if (RAILNETWORK->Router->FindRoads(position, &roadIndex, 1)) {
				Vector3 from, to;
				float distance;
				aiRoad *road = RAILNETWORK->GetRoad(roadIndex);
				int count = road->FindCurb(position, from, to, distance);
				if (count > 0 && count <= 2 && RAILNETWORK->Router->RunningOnRail(position, 5.0f) == 0xffff) {
					// Drives on, 2 meters beside the middle of the road.
					Goal.Direction.Set(to);
					Goal.Direction.Subtract(from);
					Goal.Direction.Normalize();
					bool behind = FlatDot(Goal.Position - position, Goal.Direction) < 0.0f ? true : false;
					Vector3 relative;
					relative.Subtract(position, from);
					float side = 2.0f - Goal.Direction.CrossY(relative);
					Vector3 target;
					target.Set(side * Goal.Direction.z, 0.0f, -(side * Goal.Direction.x));
					target.Add(position);
					Goal.Position.Set(target);
					if (behind)
						Goal.Direction.Scale(-1.0f);
					Goal.Position += Goal.Direction * (sim->Speed * 0.1f + 5.0f);
				}
			}
		}
		FindObstacles();

		const Vector3 &position = car->Matrix.d;
		FUN_004bbd10(position, Goal.Position, Goal.Direction, direction, Path, PathDirections);
		for (int i = 0; i < NumPathPoints; i++)
			Path[i].Add(position);
		float speed = GetCornerSpeed(direction);
		if (!Brain->IgnoresObstacles()) {
			Vector3 old;
			old.x = Goal.Position.x;
			old.z = Goal.Position.z;
			AvoidObstacles();
			float distance = Goal.Position.FlatDist(old);
			speed = sqrtf(distance * (4.0f * MPH) + speed * speed);
			FUN_004bbd10(position, Goal.Position, Goal.Direction, direction, 0, 0);
			speed = Min(speed, GetCornerSpeed(direction));
		}
		if (Goal.Speed < 133.112f)
			Goal.Speed = Min(speed, Goal.Speed);
	}
	UpdateInput();
	Brain->UpdateCar();
}
