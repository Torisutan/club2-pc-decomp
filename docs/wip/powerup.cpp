// 10 variants: only the order of the two operands of the last sum, the z of points[i] + position, differs.
// Round 7: 2 more variants without effect.
// 0x004E0E00
void mcPowerUp::DrawBolt(const Matrix34 &matrix, const Vector3 &position, float time, bool hit)
{
	time *= 0.5f;
	Vector4 head(0.85f, 0.85f, 0.95f, 1.0f);
	Vector4 tail(0.25f, 0.25f, 0.95f, 0.0f);
	Vector4 color = PowerUpGfx[Kind]->m_glowColor;
	head.x = (1.0f - color.x) * 0.5f + color.x;
	head.y = (1.0f - color.y) * 0.5f + color.y;
	head.z = (1.0f - color.z) * 0.5f + color.z;
	head.w = (1.0f - color.w) * 0.5f + color.w;
	tail = head;
	tail.w = 0.0f;
	Vector3 bias = matrix.a * 2.0f;
	DrawLightning(matrix.d, position, M34_IDENTITY, head, tail, 5, LocalRandom.irand(), 4, bias, time, false, 2.0f);
	static Vector3 points[3];
	int i;
	if (hit) {
		for (i = 0; i < 3; i++) {
			Matrix34 rotation;
			rotation.MakeRotate(matrix.c, LocalRandom.frand() * 3.14f);
			rotation.Transform(matrix.a, points[i]);
			points[i].Scale(LocalRandom.frand() * 5.0f);
		}
	}
	float pointTime = (time - 0.075f) * 2.0f;
	// The original goes one too far here: what follows the array is the flag for its constructor.
	for (i = 0; i < 4; i++) {
		DrawLightning(position, points[i] + position, M34_IDENTITY, head, tail, 5, LocalRandom.irand(), 3, Vector3(0.0f, 0.0f, 0.0f), pointTime, true, 1.0f);
	}
}

// 10 variants: only the place of target on the stack differs; retail has it where end is.
// Round 7: 4 more variants without effect.
// 0x004E1170
void mcPowerUp::DrawShooting(mcCar *car, bool backwards)
{
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	Vector4 head(0.25f, 0.25f, 0.95f, 0.25f);
	Vector4 tail(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 color = PowerUpGfx[Kind]->m_glowColor;
	head = color;
	head.w *= 0.25f;
	tail = head;
	tail.w = 0.0f;
	Vector3 start(0.0f, 0.5f, -1.0f);
	car->Matrix.Transform(start);
	mcCarPickups *pickups = car->Pickups;
	if (pickups->Target) {
		Matrix34 matrix = car->Matrix;
		matrix.d.y += 0.5f;
		matrix.d.Subtract(matrix.c);
		Vector3 target(0.0f, 0.5f, 0.0f);
		pickups->Target->Matrix.Transform(target);
		DrawBolt(matrix, target, pickups->GetTargetTime(), true);
	} else {
		float range = ShootRange;
		if (!backwards)
			range = -ShootRange;
		Vector3 end(0.0f, 0.5f, range);
		car->Matrix.Transform(end);
		Vector3 bias = end;
		car->Matrix.Transform(bias);
		bias.Normalize();
		gfxRenderState::SetZTestEnable(true);
		bool lighting = gfxRenderState::GetLighting();
		bool zWrite = gfxRenderState::GetZWriteEnable();
		gfxRenderState::SetColor(0);
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetLighting(false);
		DrawLightning(start, end, M34_IDENTITY, head, tail, 5, LocalRandom.irand(), 3, bias, 0.0f, true, 1.0f);
		gfxRenderState::SetCull(gfxCullClockwise);
		gfxRenderState::SetLighting(lighting);
		gfxRenderState::SetZWriteEnable(zWrite);
	}
}

// Round 8, 10 more variants: frame and number of instructions right, 12 lines differ, all in eye.Dist(center): retail squares dx and sums in
// place (fld st(1); fmulp st(2)), ours copies it and pops it after the root. The named distance put the transform of the hit right.
// Round 9: 10 variants: 12 lines; retail adds the squares of eye.Dist(center) as y, z, x.
// 0x004E0230
void mcPowerUpShield::Draw(mcCar *car, const Vector3 *position)
{
	float radius = car->Archetype->Bound->GetOverhang();
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetTexTransform(0, 3, true, 0, 0);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	Vector3 center = car->Archetype->Bound->GetWorldOffset(car->Matrix);
	Matrix34 world = car->Matrix;
	world.c.Scale(-1.0f);
	world.d = center;
	world.Scale(radius);
	float flash = Clamp(Flash, 0.0f, 1.0f);
	Vector4 color;
	color.x = flash * 0.35f + 0.25f;
	color.y = flash * 0.35f + 0.25f;
	color.z = flash * 0.0f + 1.0f;
	color.w = flash;
	gfxRenderState::SetColor(PackColor(color));
	gfxRenderState::SetWorld(world);
	const Vector4 &camera = gfxRenderState::GetCamera().d;
	Vector3 eye(camera.x, camera.y, camera.z);
	float distance = eye.Dist(center);
	if (distance < radius)
		gfxRenderState::SetCull(gfxCullClockwise);
	else
		gfxRenderState::SetCull(gfxCullCounterClockwise);

	// First the alpha, then the color.
	gfxRenderState::SetColorWrite(false, true);
	Matrix44 texture;
	texture.Identity();
	texture.a.Scale(2.0f);
	texture.b.Scale(2.0f);
	texture.d.Scale(2.0f);
	texture.c.x = fmodf(datTimeManager::GetElapsedTime() * 0.25f, 1.0f);
	texture.c.y = 0.0f;
	gfxRenderState::SetTexMatrix(0, texture);
	if (SphereModel)
		SphereModel->Draw(SphereModel->Shaders, 1);
	gfxRenderState::SetCull(gfxCullNone);
	gfxRenderState::SetColorWrite(true, false);
	texture.Identity();
	texture.a.Scale(8.0f);
	texture.b.Scale(8.0f);
	texture.d.Scale(8.0f);
	texture.c.x = fmodf(datTimeManager::GetElapsedTime() * 2.0f, 1.0f);
	texture.c.y = texture.d.x;
	gfxRenderState::SetTexMatrix(0, texture);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	if (SphereModel)
		SphereModel->Draw(SphereModel->Shaders, 1);
	gfxRenderState::SetTexMatrix(0, M44_IDENTITY);

	for (int i = 0; i < MaxHits; i++) {
		if (Hits[i].Time < Hits[i].Duration) {
			Vector3 point;
			car->Matrix.Transform(Hits[i].Position, point);
			Vector3 hit = point;
			world.Identity();
			world.d = center;
			world.LookAt(hit);
			Matrix44 ring;
			ring.Identity();
			float age = 1.0f / (Hits[i].Time / Hits[i].Duration);
			float size = 1.0f / Hits[i].Size;
			float scale = age * size;
			ring.a.Scale(scale);
			ring.b.Scale(scale);
			gfxRenderState::SetTexMatrix(0, ring);
			world.Scale(radius);
			unsigned char fade = (unsigned char)((1.0f - Hits[i].Time / Hits[i].Duration) * 255.0f);
			gfxRenderState::SetColor(PackColor(fade, fade, fade, 255));
			gfxRenderState::SetWorld(world);
			if (ShieldModel)
				ShieldModel->Draw(ShieldModel->Shaders, 1);
			ring.Identity();
			gfxRenderState::SetTexMatrix(0, ring);
		}
	}
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetTexTransform(0, 0, false, 0, 0);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetColor(0);
}
