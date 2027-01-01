// Functions of src/age/fx/ptx.c that are not exact yet.

// 4 lines differ: two factors and their lea in the first row of the matrix product. About 20 variants: both forms of Transform and Dot, a
// reference to the position or the particle, Matrix in a local, spark before InitSpark.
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
			Matrix->Transform(Positions[SparkCount].Position);
		SparkCount++;
	}
}

// 98 lines, size and frame (0x34) right. First difference: retail keeps pos in memory and has edi free for alpha; ours has pos in edi.
// The squares in the length: retail z, x, y; Mag gives y, z, x here and Length z, y, x (93 lines, but one instruction too many). About 20
// variants: pos before or after the life, alpha as int or changed itself, the force in one or two statements, operators for the vectors.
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
