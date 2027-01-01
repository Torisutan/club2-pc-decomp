// 9 variants: our compiler merges the ends of the two branches that scale the offset, and the fst of newPosition.y comes one instruction later.
// 0x004ADC20
void aiCopHelicopter::Fly()
{
	float seconds = datTimeManager::GetSeconds();
	Vector2 target(Target.x, Target.z);
	Vector2 position(Position.x, Position.z);
	Vector2 toTarget(target.x - position.x, target.y - position.y);
	Vector3 oldPosition = Position;
	float distance = sqrtf(toTarget.Mag2());
	toTarget.Scale(1.0f / distance);

	Vector2 velocity(Direction.x, Direction.z);
	velocity.Scale(Speed);
	velocity.AddScaled(toTarget, Acceleration * distance * seconds);
	velocity.x += TargetAcceleration * TargetVelocity.x * seconds;
	velocity.y += TargetAcceleration * TargetVelocity.z * seconds;
	Vector2 newPosition(velocity.x * seconds + oldPosition.x, velocity.y * seconds + oldPosition.z);

	// Not too close to the target and not too far away.
	float minDistance = MinDistance;
	float maxDistance = MaxDistance;
	float radius;
	mcAutoCopNode *area = aiCopMgr::FindRespawnImmuneArea(Vector3(newPosition.x, 0.0f, newPosition.y), radius);
	if (area) {
		target.x = area->Position.x;
		target.y = area->Position.z;
		minDistance = radius;
		maxDistance = radius + 1.0f;
	}
	Vector2 offset(newPosition.x - target.x, newPosition.y - target.y);
	distance = sqrtf(offset.Mag2());
	if (distance < minDistance) {
		float scale = minDistance / distance;
		Unknown24 = Max(Unknown24 - 1, 0);
		offset.Scale(scale);
	} else if (distance > maxDistance) {
		float scale = maxDistance / distance;
		Unknown24++;
		offset.Scale(scale);
	}

	if (!Pursuit.Racer && Path && !Path->IsAtEnd()) {
		float height = Path->GetHeightOffset();
		if (height != -1.0f)
			Height = (height - LastHeight) * Fraction + Target.y + LastHeight;
	} else {
		Height = (FlightHeight + Target.y - Position.y) * datTimeManager::GetSeconds() * 0.333f + Position.y;
	}
	Position.Set(target.x, Height, target.y);
	Position.x += offset.x;
	Position.z += offset.y;

	Direction.Subtract(Position, oldPosition);
	Speed = Direction.Mag();
	Direction.Scale(1.0f / Speed);
	Speed /= seconds;
	Speed -= Drag * Speed;
	Speed = Clamp(Speed, 5.0f, 200.0f * MPH);
}

// 6 variants: only three instructions (lea twice, fld once) come one place later than in retail.
// 0x004AE200
void aiCopHelicopter::DrawLight()
{
	if (!Enabled)
		return;
	Matrix34 matrix;
	matrix.Identity();
	matrix.LookAt(Position, LightEnd);
	Matrix34 lightMatrix = matrix;
	matrix.a.Scale(20.0f);
	matrix.b.Scale(20.0f);
	matrix.c.Scale(100.0f);

	Vector3 beam;
	beam = LightEnd - Position;
	beam.Scale(HitFraction);
	float length = beam.Mag();
	float width = length * 0.1f;
	Vector3 camera = (const Vector3 &)gfxRenderState::GetCamera().d;

	// The beam from the side: a picture that turns to the camera.
	Matrix34 glow;
	glow.b = LightEnd - Position;
	glow.b.Normalize();
	glow.c = camera;
	glow.a.Cross(glow.b, glow.c);
	glow.c.Cross(glow.b, glow.a);
	glow.Normalize();
	glow.d = Position;
	gfxRenderState::SetWorld(glow);
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 0x80);
	gfxRenderState::SetTexture(GlowTexture);
	bool zWrite = gfxRenderState::GetZWriteEnable();
	gfxRenderState::SetZWriteEnable(false);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(BeamColor);
	float side = length * (0.4f / 3.0f);
	vglTexCoord2f(0.0f, 1.0f);
	vgl_VERTEX_VCT1(-side, 0.0f, 0.0f);
	vglTexCoord2f(0.0f, 1.0f - HitFraction);
	vgl_VERTEX_VCT1(-side, length, 0.0f);
	vglTexCoord2f(1.0f, 1.0f);
	vgl_VERTEX_VCT1(side, 0.0f, 0.0f);
	vglTexCoord2f(1.0f, 1.0f - HitFraction);
	vgl_VERTEX_VCT1(side, length, 0.0f);
	vglEnd();
	gfxRenderState::SetZWriteEnable(zWrite);
	GLOWS->DrawBeam(lightMatrix, GroundColor);

	Matrix34 cone;
	cone.c = lightMatrix.c;
	cone.d = lightMatrix.d;
	cone.a.Cross(cone.c, HitNormal);
	cone.b.Cross(HitNormal, cone.a);
	cone.b.Normalize();
	cone.a.Normalize();
	cone.a.Scale(width * 2.0f);
	cone.b.Scale(width * 2.0f);
	cone.c.Scale(length + 0.25f);
	Beam->Width = width;
	Beam->Length = length;
	Beam->Add(cone, 0);
}

// 9 variants: only LightEnd.x + Position.x is added in the other order, retail loads LightEnd.x first.
// Another 5: no change.
// 0x004AE9F0
void aiCopHelicopter::Search()
{
	if (Pursuit.Racer) {
		if (!CalledCops) {
			aiCopMgr::CallCops(0, &Pursuit);
			CalledCops = true;
		} else {
			AUDIOMGR->FUN_0052b3e0(true);
		}
	} else {
		for (int i = 0; i < RACERS->Count; i++) {
			mcRacer *racer = RACERS->Racers[i];
			if (racer) {
				const Vector3 &position = racer->Car->GetSim()->GetICS()->GetMatrix().d;
				if (fabsf(position.y - HitPosition.y) < MaxHeightDifference) {
					float dx = position.x - LightPosition.x;
					float dz = position.z - LightPosition.z;
					float radius = FindRadius + LightRadius;
					if (dx * dx + dz * dz < radius * radius) {
						Pursuit.Racer = racer;
						Pursuit.Level = 0;
						AUDIOMGR->FUN_0052b280(0);
						AUDIOMGR->FUN_0052b3b0(true);
						CalledCops = false;
					}
				}
			}
		}
	}

	LightEnd = LightPosition;
	LightEnd.Subtract(Position);
	LightEnd.Scale(1.25f);
	LightEnd.Add(Position);
	phSegment up;
	up.Set(LightEnd, Position);
	phSegment down;
	down.Set(Position, LightEnd);
	bool found = false;
	HitFraction = 2.0f;
	phIntersection intersection;
	if (PHLEVEL->TestSegment(&up, &intersection, 0, 0x11)) {
		HitPosition = intersection.Position;
		HitFraction = 1.0f - intersection.Distance;
		found = true;
	}
	if (PHLEVEL->TestSegment(&down, &intersection, 0, 0x11) && intersection.Distance < HitFraction) {
		HitPosition = intersection.Position;
		HitFraction = intersection.Distance;
		HitNormal = intersection.Normal;
	} else if (!found) {
		HitPosition = Target;
		HitFraction = 1.0f;
		HitNormal.Set(0.0f, 1.0f, 0.0f);
	}
}
