// Only the place of a few loads differs. The compiler unrolls the loop, and only parameters of an inline function put t3 in
// memory as retail has it. 10 variants.
inline float Hermite(float t, float t2, float t3, float startTangent, float endTangent)
{
	return (t3 - 2.0f * t2 + t) * startTangent + (t3 - t2) * endTangent;
}

// The size of a drop at each moment of its life: it gets wider all the time, and higher and lower again.
// 0x004C59D0
void mcCarModel::ComputeRainRadius()
{
	for (int i = 0; i < swPtxBirthRule::KeyCount; i++) {
		float t = i * (1.0f / swPtxBirthRule::KeyCount);
		float height = Hermite(t, t * t, t * t * t, RainStartTangent, RainEndTangent);
		Rain->Rule->Keys[i].Radius.x = Lerp(t, RainStartWidth, RainEndWidth);
		Rain->Rule->Keys[i].Radius.y = height;
		Rain->Rule->Keys[i].Radius.y *= RainStretch;
	}
}

// How many particles to leave on the way, so that they touch.
inline float GetSteps(float distance, float size)
{
	if (size < 0.05f)
		size = 0.05f;
	float steps = distance / size;
	if (steps < datTimeManager::GetTimeWarp())
		steps = datTimeManager::GetTimeWarp();
	return steps;
}

// On a surface of the kind that has this effect, a guess.
inline bool IsInWater(const vehWheel *wheel)
{
	enum { PTX_WATER = 6 };
	return wheel->OnGround && (wheel->Material->PtxIndex[0] == PTX_WATER || wheel->Material->PtxIndex[1] == PTX_WATER);
}

// 10 variants: the division of the distance by the size keeps the size on the stack in retail (fdiv st(1); fxch; fstp)
// 0x004C4600
void mcCarModel::UpdateMissile()
{
	Vector3 velocity(MissileVelocity);
	Vector3 move = MissileVelocity * datTimeManager::GetSeconds();
	float distance = MissileVelocity.Mag() * datTimeManager::GetSeconds();
	float steps = GetSteps(distance, MissileFire->Rule->Keys[0].Radius.x);
	float fireLife = MissileFire->Rule->Life;
	float smokeLife = MissileSmoke->Rule->Life;
	if (steps < 5.0f) {
		float scale = 5.0f - steps;
		MissileFire->Rule->Life = fireLife * scale;
		MissileSmoke->Rule->Life = smokeLife * scale;
	}
	int count = (int)steps;
	MissileSpew += steps - count;
	if (MissileSpew > 1.0f) {
		int more = (int)MissileSpew;
		count += more;
		MissileSpew -= more;
	}
	Vector3 fireVelocity(MissileFire->Rule->Velocity);
	Vector3 smokeVelocity(MissileSmoke->Rule->Velocity);
	MissileFire->Rule->Velocity = fireVelocity + velocity * 0.75f;
	MissileSmoke->Rule->Velocity = smokeVelocity + velocity * 0.75f;
	Vector3 position = MissileMatrix.d + MissileMatrix.c * 0.4f;
	for (int i = 0; i < count; i++) {
		float t = i / (float)count;
		MissileFire->Position = position - move * t;
		MissileFire->Birth(1);
		MissileSmoke->Position = position - move * t;
		MissileSmoke->Birth(1);
	}
	MissileFire->Rule->Velocity = fireVelocity;
	MissileSmoke->Rule->Velocity = smokeVelocity;
	MissileFire->Rule->Life = fireLife;
	MissileSmoke->Rule->Life = smokeLife;
}

// 9 variants: the same division as in UpdateMissile
// 0x004C73C0
void mcCarModel::UpdateExplosion()
{
	vehCarSim *carSim = CarSim;
	if (!carSim->Damage || !carSim->Damage->Exploded)
		return;
	Vector3 move = carSim->Collider->InertialCS->Velocity * datTimeManager::GetSeconds();
	float distance = carSim->Speed * datTimeManager::GetSeconds();
	float steps = GetSteps(distance, ExplosionFire->Rule->Keys[0].Radius.x);
	float fireLife = ExplosionFire->Rule->Life;
	float smokeLife = ExplosionSmoke->Rule->Life;
	if (steps < 5.0f) {
		float scale = 5.0f - steps;
		ExplosionFire->Rule->Life = fireLife * scale;
		ExplosionSmoke->Rule->Life = smokeLife * scale;
	}
	int count = (int)steps;
	ExplosionSpew += steps - count;
	if (ExplosionSpew > 1.0f) {
		int more = (int)ExplosionSpew;
		count += more;
		ExplosionSpew -= more;
	}
	Vector3 fireVelocity(ExplosionFire->Rule->Velocity);
	Vector3 smokeVelocity(ExplosionSmoke->Rule->Velocity);
	Vector3 position(0.0f, 0.0f, -1.0f);
	Matrix->Transform(position);
	Vector3 velocity;
	carSim->Collider->InertialCS->GetLocalVelocity(position, velocity, 0);
	ExplosionFire->Rule->Velocity = fireVelocity + velocity * 0.75f;
	ExplosionSmoke->Rule->Velocity = smokeVelocity + velocity * 0.75f;
	for (int i = 0; i < count; i++) {
		float t = i / (float)count;
		ExplosionFire->Position = position - move * t;
		ExplosionFire->Birth(1);
		ExplosionSmoke->Position = position - move * t;
		ExplosionSmoke->Birth(1);
	}
	ExplosionFire->Rule->Velocity = fireVelocity;
	ExplosionSmoke->Rule->Velocity = smokeVelocity;
	ExplosionFire->Rule->Life = fireLife;
	ExplosionSmoke->Rule->Life = smokeLife;
}

// 10 variants: order of the operands in one cross product and of the additions after LookAt
// 0x004CA500
void mcCarModel::Update()
{
	UpdatePanels();
	if (Exhaust)
		Exhaust->Update();
	GroundMatrix.Set(*Matrix);
	Vector3 start(Matrix->d);
	Vector3 end(Matrix->d);
	start.y += 0.5f;
	end.y -= 3.0f;
	phSegment probe;
	probe.Set(start, end);
	phIntersection ground;
	if (PHLEVEL->TestSegment(&probe, &ground, 0, 0x11)) {
		GroundMatrix.b = ground.Normal;
		GroundMatrix.a.Cross(GroundMatrix.b, Matrix->c);
		GroundMatrix.c.Cross(GroundMatrix.a, GroundMatrix.b);
		GroundMatrix.d = ground.Position;
		GroundMatrix.d.y += 0.05f;
		GroundFraction = ground.Distance;
	} else {
		GroundFraction = 1.0f;
		GroundMatrix.d.y = -10000.0f;
	}
	if (MissileActive) {
		UpdateMissile();
		float fall = -MissilePitch;
		if (fall < 0.0f)
			fall = 0.0f;
		MissileVelocity.y -= datTimeManager::GetSeconds() * fall * 90.0f;
		Vector3 move = MissileVelocity * datTimeManager::GetSeconds();
		{
			Vector3 ahead;
			ahead.Add(MissileVelocity, MissileMatrix.d);
			MissileMatrix.LookAt(ahead);
		}
		Vector3 from(MissileMatrix.d);
		Vector3 target = MissileMatrix.d + move * 4.0f;
		phSegment way;
		way.Set(from, target);
		phIntersection hit;
		if (PHLEVEL->TestSegment(&way, &hit, 0, 0x1f) && !MissileHit) {
			MissileHit = true;
			MissileTime = 0.0f;
		}
		MissileTime -= datTimeManager::GetSeconds();
		MissileMatrix.d += move;
		if (MissileTime <= 0.0f) {
			Matrix34 matrix;
			matrix.c = MissileMatrix.b;
			matrix.a.Set(MissileMatrix.a);
			if (MissileHit)
				matrix.b = MissileMatrix.c;
			else
				matrix.b = -MissileMatrix.c;
			matrix.d.Set(MissileMatrix.d);
			FUN_00508dd0(matrix, 0.4f, 4.0f, 24000.0f, -1);
			MissileActive = false;
			MissileHit = false;
			MissileSound->Stop();
		} else {
			MissileSound->SetPosition(Matrix->d);
		}
	}
	if (UnknownA164) {
		CopLightTime += datTimeManager::GetSeconds() * 9.0f;
		for (int i = 0; i < GetType()->NumCopLights; i++)
			CopLights[i].RotateY(datTimeManager::GetSeconds() * 15.0f);
	}
	DrawnTrunkAngle = UpdateTrunk();
}

// 10 variants: retail has the test of the right wheel in the first condition inlined, ours calls IsInWater there
// 0x004C5E50
void mcCarModel::UpdateWaterTrails()
{
	vehCarSim *carSim = CarSim;
	bool inWater = false;
	if (carSim->Fluid->IsActive())
		inWater = true;
	else if (IsInWater(carSim->WheelFrontLeft)) {
		if (carSim->WheelFrontRight && IsInWater(carSim->WheelFrontRight))
			inWater = true;
		else if (carSim->WheelFrontRight)
			inWater = true;
	}
	float amount = (carSim->Speed - 3.0f) * 0.1f;
	if (amount < 0.0f)
		amount = 0.0f;
	else if (amount > 1.0f)
		amount = 1.0f;
	Ripples.Update(*Matrix, inWater && SWPTX->Birth, amount);
	const Vector3 &left = carSim->WheelFrontLeft->WheelMatrix.d;
	Vector3 right(carSim->WheelFrontRight ? carSim->WheelFrontRight->WheelMatrix.d : left);
	Matrix34 matrix;
	matrix.Set3x3(*Matrix);
	matrix.a.Scale(-1.0f);
	matrix.d.Set(left);
	Matrix34 rightMatrix;
	rightMatrix.Set3x3(*Matrix);
	rightMatrix.d.Set(right);
	WaterTrails[0].Update(matrix, IsInWater(carSim->WheelFrontLeft) && SWPTX->Birth, amount);
	WaterTrails[1].Update(rightMatrix, IsInWater(carSim->WheelFrontRight ? carSim->WheelFrontRight : carSim->WheelFrontLeft) && SWPTX->Birth, amount);
	WaterTrails[0].Draw();
	WaterTrails[1].Draw();
}

// 10 variants: only the scheduling of the first sum (Matrix->a + up) differs, by one instruction. phInertialCS::GetVelocity() is
// an inline accessor that returns Velocity as a const reference; it is not in collider.h yet, and without it the compiler shares
// one pointer between the three reads, which retail does not. IsInWater is above.
// 0x004C6170
void mcCarModel::UpdateShallowWater()
{
	if (!ShallowWater)
		return;
	Rain->Position = Matrix->d;
	vehCarSim *carSim = CarSim;
	Vector3 move = carSim->GetICS()->GetVelocity() * datTimeManager::GetSeconds();
	float amount = (carSim->Speed - 10.0f) * 0.04f;
	if (amount > 1.0f)
		amount = 1.0f;
	else if (amount < 0.0f)
		amount = 0.0f;
	Vector3 backLeft, backRight, frontLeft, frontRight;
	backLeft = carSim->WheelBackLeft->WheelMatrix.d;
	if (carSim->WheelBackRight)
		backRight = carSim->WheelBackRight->WheelMatrix.d;
	else
		backRight = carSim->WheelBackLeft->WheelMatrix.d;
	frontLeft = carSim->WheelFrontLeft->WheelMatrix.d;
	if (carSim->WheelFrontRight)
		frontRight = carSim->WheelFrontRight->WheelMatrix.d;
	else
		frontRight = carSim->WheelFrontLeft->WheelMatrix.d;
	float side = 4.0f * amount;
	Vector3 rightVelocity, leftVelocity;
	rightVelocity = carSim->GetICS()->GetVelocity();
	const Vector3 &up = Matrix->b;
	rightVelocity += (Matrix->a + up) * side;
	leftVelocity = carSim->GetICS()->GetVelocity();
	leftVelocity += (-Matrix->a + Matrix->b) * side;
	static float spew;                                   // 0x006993B0
	int count = (int)amount;
	spew += amount - count;
	if (spew > 1.0f) {
		int more = (int)spew;
		count += more;
		spew -= more;
	}
	if (count > 10)
		count = 10;
	for (int i = 0; i < count; i++) {
		float t = i / amount;
		ShallowWater->Rule->Velocity = leftVelocity;
		if (IsInWater(carSim->WheelBackLeft)) {
			ShallowWater->Position = backLeft + move * t;
			ShallowWater->Birth(1);
		}
		ShallowWater->Rule->Velocity = leftVelocity;
		if (IsInWater(carSim->WheelFrontLeft)) {
			ShallowWater->Position = frontLeft + move * t;
			ShallowWater->Birth(1);
		}
		ShallowWater->Rule->Velocity = rightVelocity;
		if (carSim->WheelBackRight) {
			if (IsInWater(carSim->WheelBackRight)) {
				ShallowWater->Position = backRight + move * t;
				ShallowWater->Birth(1);
			}
		} else if (IsInWater(carSim->WheelBackLeft)) {
			ShallowWater->Position = backRight + move * t;
			ShallowWater->Birth(1);
		}
		ShallowWater->Rule->Velocity = rightVelocity;
		if (carSim->WheelFrontRight) {
			if (IsInWater(carSim->WheelFrontRight)) {
				ShallowWater->Position = frontRight + move * t;
				ShallowWater->Birth(1);
			}
		} else if (IsInWater(carSim->WheelFrontLeft)) {
			ShallowWater->Position = frontRight + move * t;
			ShallowWater->Birth(1);
		}
	}
}
