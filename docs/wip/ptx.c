// Functions of src/age/fx/ptx.c that are not exact yet.

// The terms of the sum in the squared distance are in another order.
// 0x005776D0
float fxParticles::GetDetail(const Vector3 &position)
{
	if (FarDetail == NearDetail)
		return NearDetail;

	float nearest = 1e13f;
	for (int i = 0; i < CameraCount; i++) {
		Vector3 offset;
		offset.Subtract(position, Cameras[i]);
		float distance = offset.Mag2();
		if (distance < nearest)
			nearest = distance;
	}

	float t = (sqrtf(nearest) - NearDistance) / (FarDistance - NearDistance);
	if (t < 0.0f)
		t = 0.0f;
	else if (t > 1.0f)
		t = 1.0f;
	return t * (FarDetail - NearDetail) + NearDetail;
}

// The products of the matrix are in another order.
// 0x005778C0
void fxParticles::Blast(int count, asBirthRule *rule)
{
	if (!rule) {
		if (!BirthRule) {
			Errorf("fxParticles::Blast()- No BirthRule");
			return;
		}
		rule = BirthRule;
	}

	if (SparkCount + count > MaxSparks)
		count = MaxSparks - SparkCount;
	if (count < 0)
		return;

	while (count--) {
		rule->InitSpark(&Sparks[SparkCount], *this, SparkCount);
		asSparkInfo &spark = Sparks[SparkCount];
		spark.Color[0] = spark.Color[0] * Intensity;
		spark.Color[1] = spark.Color[1] * Intensity;
		spark.Color[2] = spark.Color[2] * Intensity;
		if (Matrix)
			Matrix->Transform(Positions[SparkCount].Position, Positions[SparkCount].Position);
		SparkCount++;
	}
}

// The loads before the loop are in another order.
// 0x00577CA0
void fxMeshCard::Draw(const asSparkPos *sparks, int count)
{
	while (count--) {
		int frame = sparks->TexFrame;
		int rotation = sparks->Rotation;
		float radius = sparks->Radius;
		const Vector2 *texCoord = &TexCoords[frame * MaxVertices];
		const Vector2 *position = &Positions[(rotation & (Rotations - 1)) * MaxVertices];
		const Matrix44 &camera = gfxRenderState::GetCamera();
		vglColor(sparks->Color);
		vglBegin(gfxTriangleFan, VertexCount);
		for (int i = 0; i < VertexCount; i++) {
			vglTexCoord2f(texCoord->x, texCoord->y);
			float x = radius * position->x;
			float y = radius * position->y;
			vglVertex3f(x * camera.a.x + y * camera.b.x + sparks->Position.x,
				x * camera.a.y + y * camera.b.y + sparks->Position.y,
				x * camera.a.z + y * camera.b.z + sparks->Position.z);
			texCoord++;
			position++;
		}
		vglEnd();
		sparks++;
	}
}

// The same, and the color is put together in another way.
// 0x00577DD0
void fxMeshCard::DrawShadows(const asSparkPos *sparks, int count)
{
	while (count--) {
		if (sparks->Flags & asBirthRule::FLAG_SHADOW && sparks->Position.y - sparks->Height > 0.01f) {
			int frame = sparks->TexFrame;
			int rotation = sparks->Rotation;
			float radius = sparks->Radius;
			const Vector2 *texCoord = &TexCoords[frame * MaxVertices];
			const Vector2 *position = &Positions[(rotation & (Rotations - 1)) * MaxVertices];
			unsigned int color = sparks->Color;
			vglColor(PackColor((color & 0xFF) >> 1, (color >> 8 & 0xFF) >> 1, (color >> 16 & 0xFF) >> 1, color >> 24));
			vglBegin(gfxTriangleFan, VertexCount);
			for (int i = 0; i < VertexCount; i++) {
				vglTexCoord2f(texCoord->x, texCoord->y);
				float x = radius * position->x;
				float y = radius * position->y;
				vglVertex3f(x + y * 0.0f + sparks->Position.x, x * 0.0f + y * 0.0f + sparks->Height, x * 0.0f + y + sparks->Position.z);
				texCoord++;
				position++;
			}
			vglEnd();
		}
		sparks++;
	}
}

// Only registers, the place of pos in memory and the order of the squares in the length differ.
// 0x00578230
void fxParticles::Update()
{
	float seconds = datTimeManager::GetSeconds();
	float frames = seconds * 60.0f;
	Time += seconds;

	asBirthRule *rule = BirthRule;
	if (rule && (Time < rule->SpewTimeLimit || rule->SpewTimeLimit == 0.0f)) {
		float spew = GetDetail(rule->Position) * rule->SpewRate * seconds + SpewCount;
		int count = (int)spew;
		SpewCount = spew - count;
		if (spew >= 1.0f)
			Blast(count, 0);
	}

	int i = 0;
	while (i < SparkCount) {
		asSparkInfo *info = &Sparks[i];
		asSparkPos *pos = &Positions[i];
		info->Life -= seconds;
		if (info->Life <= 0.0f || Positions[i].Position.y < -50.0f || !pos->Colors[3]) {
			SparkCount--;
			Sparks[i] = Sparks[SparkCount];
			Positions[i] = Positions[SparkCount];
			continue;
		}

		Vector3 velocity;
		velocity.Add(info->Velocity, Wind);
		Vector3 force;
		force.Scale(velocity, -(velocity.Mag() * info->Drag));
		force.y += info->Gravity;
		info->Velocity.AddScaled(force, seconds);
		Positions[i].Position.AddScaled(info->Velocity, seconds);

		short alpha = info->Color[3];
		if (info->DAlpha && alpha > 0) {
			int change = (int)(info->DAlpha * frames);
			if (alpha + change < 0)
				info->Color[3] = 0;
			else
				info->Color[3] += change;
		}
		Positions[i].Color = PackColor(info->Color[0], info->Color[1], info->Color[2], info->Color[3]);
		Positions[i].Rotation += (int)(info->DRotation * frames);
		Positions[i].Radius += info->DRadius * frames;

		if (pos->Flags & asBirthRule::FLAG_STICK && Positions[i].Position.y < pos->Height) {
			Positions[i].Position.y = pos->Height;
			info->Gravity = 0.0f;
			info->Velocity.Zero();
			info->Life = 0.0f;
		} else if (pos->Flags & asBirthRule::FLAG_BOUNCE && pos->Radius + pos->Height > Positions[i].Position.y) {
			Positions[i].Position.y = pos->Height;
			if (info->Velocity.y < 0.0f) {
				float damp = info->Damp;
				info->Velocity.x *= damp;
				info->Velocity.y = -(info->Velocity.y * damp);
				info->Velocity.z *= damp;
			}
		}

		if (pos->Flags & asBirthRule::FLAG_ANIMATE) {
			int first = info->TexFrameStart;
			int last = info->TexFrameEnd;
			if (first < last)
				Positions[i].TexFrame = first + (Positions[i].TexFrame - first + 1) % (last - first);
		}
		i++;
	}

	if (CullRadius > 0.0001f && VisibleFrames > 0)
		VisibleFrames--;
}
