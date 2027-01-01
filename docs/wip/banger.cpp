// These also need ph/boundsphere.h, vector/pack.h, mcai/trafficlight.h and mceffects/glass.h.
// 0x00474190
// Only the order of the two products under the first square root differs.
void mcBangerFixed::Init(const char *name, mcBangerType *type)
{
	Model.Init(LEVEL->PropFolder, type, name);
	SetArchetype(mcArchetypeBreak::Get(Model.GetType()->Name));
	if (!Archetype) {
		Errorf("mcBangerFixed:Init(): Archetype %s not found!", Model.GetType()->Name);
		return;
	}
	if (!Archetype->Bound) {
		Errorf("mcBangerFixed:Init(): Archetype %s bound is not found!", Model.GetType()->Name);
		return;
	}

	Vector3 size;
	Archetype->Bound->GetSize(size);
	Archetype->SetTypeFlags(0x1000, true);
	if (sqrtf(size.x * size.x + size.z * size.z) > 1.0f)
		Archetype->SetTypeFlags(0x10000, true);
	else
		Archetype->SetTypeFlags(0x10000, false);
	PHLEVEL->AddFixedObject(this);

	if (Model.GetType()->Obstacle) {
		const phBound *bound = Archetype->Bound;
		float minRadius = sqrtf(bound->Min.x * bound->Min.x + bound->Min.z * bound->Min.z);
		float maxRadius = sqrtf(bound->Max.x * bound->Max.x + bound->Max.z * bound->Max.z);
		Size = Max(minRadius, maxRadius) + 0.5f;
		Size = Clamp(Size, 1.0f, 3.0f);
		RAILNETWORK->Obstacles->Update(this);
	}
}

// 0x00477760
// Only the order of base and index in the addresses of the parts differs.
void mcBanger::Reset()
{
	Matrix34 matrix;
	GetStartMatrix(matrix);
	Matrix.Set(matrix);
	if (Animation) {
		Animation->Reset(this);
		Model.Prop.SetMatrix(Animation->Matrices, Model.Type->Far);
	} else {
		Model.Prop.SetMatrix(&Matrix, Model.Type->Far);
	}
	Model.Prop.SetVisible(true);

	if (LevelIndex != NoLevelIndex) {
		if (LevelIndex != StartLevelIndex)
			PHLEVEL->DeleteObject(LevelIndex);
		PHLEVEL->EnableObject(StartLevelIndex, 0);
	}
	for (int i = 0; i < Unknown0E; i++) {
		Parts[i].Prop.SetVisible(false);
		if (Parts[i].LevelIndex != NoLevelIndex)
			PHLEVEL->DeleteObject(Parts[i].LevelIndex);
	}
	for (i = 0; i < Model.Type->NumParticles; i++)
		BANGERPTX->Reset();
	Unknown0F = 0;
}

// 0x004768F0
// Only the order of the products in the turned axis and base and index of one address (BirthRules[i]) differ.
void mcBanger::Update(bool addParticles)
{
	if (addParticles) {
		for (int i = 0; i < Model.Type->NumParticles; i++) {
			mcBangerBirthRule *rule = Model.Type->BirthRules[i];
			if (rule->AlwaysOn) {
				AddParticles(i, 1.0f);
			} else if (rule->SprayAfterBroken && Unknown0F) {
				if (rule->SpewTimeLimit == 0.0f || GetTimeSinceBreak() < rule->SpewTimeLimit)
					AddParticles(i, 1.0f);
			}
		}
		if (Model.Type->HasEffect(mcBangerType::SPARK)) {
			const mcBangerBirthRule *rule = Model.Type->Spark;
			if (rule->AlwaysOn)
				AddSparks(1.0f);
			else if (rule->SprayAfterBroken && Unknown0F && (rule->SpewTimeLimit == 0.0f || !(GetTimeSinceBreak() > rule->SpewTimeLimit)))
				AddSparks(0.5f);
		}
	}

	if (Unknown0F & FLAG_BROKEN) {
		Model.Prop.SetMatrix(&Matrix, Model.Type->Far);
		if (Unknown0F & FLAG_BROKEN && Archetype->GetType() == mcArchetypeBreak::ARCHETYPE_BREAK) {
			int seconds = ((mcArchetypeBreak *)Archetype)->DisappearsAfterBreak;
			if (seconds > 0) {
				float time = seconds;
				if ((time > 1.0f || !Unknown0E) && GetTimeSinceBreak() >= time)
					Remove(false);
			}
		}
	}

	if (Animation) {
		Animation->Update(this);
		Matrix.Set(*Animation->Matrices);
		PHLEVEL->UpdateObject(LevelIndex);
	}

	if (Model.Type->Constrained) {
		mcHingeCollider *collider = (mcHingeCollider *)PHLEVEL->GetCollider(LevelIndex);
		if (collider) {
			Vector3 axis;
			collider->GetMatrix().Transform3x3(Model.Type->UnknownAxis114, axis);
			float angle = collider->RestoreAxis.Dot(axis);
			if (collider->Sleep->IsAsleep() && fabsf(angle) > 0.02f)
				collider->Sleep->Reset();
			if (collider->Sleep->IsAwake()) {
				phInertialCS *inertialCS = collider->InertialCS;
				float force = Model.Type->RotationDir.Dot(inertialCS->AngInertia) * Model.Type->RotationRestore * angle;
				Vector3 torque;
				torque.Set(Model.Type->RotationDir);
				torque.Scale(force);
				if (inertialCS)
					inertialCS->AddTorque(torque);
			}
		}
	}
}

// 0x00475A50
// The load of NumParts stands a few instructions later, and the pointer to the phInertialCS is in ecx instead of eax. Everything else is the same.
void mcBanger::AddSparks(float strength)
{
	const mcBangerType *type = Model.Type;
	Vector3 position = type->Spark->Position;
	char numParts = type->NumParts;
	Vector4 colorBirth;
	colorBirth.Set(1.0f, 1.0f, 1.0f, 1.0f);
	Vector4 colorDeath;
	colorDeath.Set(1.0f, 1.0f, 1.0f, 0.0f);

	Matrix34 matrix;
	if (numParts)
		matrix.Set(Parts[0].Matrix);
	else
		matrix.Set(Matrix);
	position.Dot(matrix);
	Vector3 velocity(0.0f, 0.0f, 0.0f);

	if (Unknown0F) {
		phCollider *collider;
		if (numParts)
			collider = PHLEVEL->GetCollider(Parts[0].LevelIndex);
		else
			collider = PHLEVEL->GetCollider(LevelIndex);
		if (collider) {
			phInertialCS *inertialCS = collider->InertialCS;
			if (inertialCS)
				inertialCS->GetLocalVelocity(position, velocity, 0);
			else
				velocity.Zero();
		}
	} else {
		GetLocalVelocity(position, velocity);
	}
	velocity.Scale(datTimeManager::GetSeconds());

	float rate = type->Spark->EmitRate;
	int count = ScaleParticleCount((int)(rate * strength));
	const mcBangerBirthRule *rule = type->Spark;
	float life = rule->Life;
	Vector3 start;
	start.Subtract(position, velocity);
	FUN_005073f0(count, position, start, rule->Velocity, rule->VelocityVar, colorBirth, colorDeath, life,
		Matrix.d.y, rule->Keys[0].Radius.x);
	if (type->ParticleSound && !type->ParticleSound->IsPlaying())
		type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);
}

// 0x00474FC0
// Only one jump: retail merges the two conversions of GetCount into one, this code keeps both.
bool mcBangerFixed::Virtual18(phImpact *impact, phInst *other)
{
	float force = impact->GetTotalImpulse(this).Mag2();
	float strength = force * 0.00001f;
	if (force > 0.0f)
		force = sqrtf(force);
	if (strength > 1.0f)
		strength = 1.0f;

	if (Model.Type->HasEffect(mcBangerType::SPARK)) {
		Vector4 colorBirth;
		colorBirth.Set(1.0f, 1.0f, 1.0f, 1.0f);
		Vector4 colorDeath;
		colorDeath.Set(1.0f, 1.0f, 1.0f, 0.0f);
		Vector3 position;
		position = Model.Type->Spark->GetPosition();
		Matrix.Transform(position);
		int count = Model.Type->Spark->GetCount(strength);
		Vector3 velocity;
		GetLocalVelocity(position, velocity);
		velocity.Scale(datTimeManager::GetSeconds());
		if (Model.Type->Spark->MinForceToSpawn < force) {
			count = ScaleParticleCount(count);
			const mcBangerBirthRule *rule = Model.Type->Spark;
			float life = rule->Life;
			Vector3 end;
			end.Add(position, velocity);
			FUN_005073f0(count, position, end, rule->Velocity, rule->VelocityVar, colorBirth, colorDeath,
				life, Matrix.d.y, rule->Keys[0].Radius.x);
		}
		if (Model.Type->ParticleSound && !Model.Type->ParticleSound->IsPlaying())
			Model.Type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);
	}

	if (force > 500.0f)
		PlayBumpSound(force);
	for (int i = 0; i < Model.Type->NumParticles; i++) {
		if (Model.Type->BirthRules[i]->MinForceToSpawn < force)
			AddParticles(i, strength);
	}
	return true;
}

// 0x00474940
// Only the order of a few instructions differs: the multiplication with the intensity, and the addresses of the two colours of the rule.
void mcBangerFixed::AddParticles(int index, float strength)
{
	const mcBangerType *type = Model.Type;
	const Matrix34 &matrix = Matrix;
	float rate = type->BirthRules[index]->EmitRate;
	if (type->BirthRules[index]->ImpactStrengthAffectsSpawnRate)
		rate *= strength;
	int count = ScaleParticleCount((int)rate);
	Vector3 position;
	position = type->BirthRules[index]->GetPosition();
	position.Dot(matrix);
	if (type->ParticleSound && !type->ParticleSound->IsPlaying())
		type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);

	Vector4 oldBirth(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 oldDeath(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 birth(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 death(0.0f, 0.0f, 0.0f, 0.0f);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcLight *lights[2];
		lights[0] = 0;
		Vector4 ambient;
		ambient.Set(LEVEL->Ambient);
		LEVEL->FindLights(position, lights, 2);
		float radius = LEVEL->LightRadius;
		float falloff = 1.0f / (radius * radius);
		float intensity = LEVEL->LightIntensity * 1.4f;
		intensity *= 0.02f;
		if (lights[0]) {
			float amount = 1.0f - lights[0]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[0]->Type->Color;
				lightColor.Scale(amount * lights[0]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		if (lights[1]) {
			float amount = 1.0f - lights[1]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[1]->Type->Color;
				lightColor.Scale(amount * lights[1]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		Vector4 color;
		color = ambient;
		if (color.x > 1.0f)
			color.x = 1.0f;
		if (color.y > 1.0f)
			color.y = 1.0f;
		if (color.z > 1.0f)
			color.z = 1.0f;

		mcBangerBirthRule *rule = type->BirthRules[index];
		float emissive = rule->Emissive;
		color.x += (1.0f - color.x) * emissive;
		color.y += (1.0f - color.y) * emissive;
		color.z += (1.0f - color.z) * emissive;
		oldBirth = rule->GetColorBirth();
		oldDeath = rule->GetColorDeath();
		birth.Set(oldBirth.x * color.x, oldBirth.y * color.y, oldBirth.z * color.z, oldBirth.w);
		death.Set(oldDeath.x * color.x, oldDeath.y * color.y, oldDeath.z * color.z, oldDeath.w);
		rule->SetColorBirth(birth);
		rule->SetColorDeath(death);
		rule->ComputeColor();
	}
	BANGERPTX->Birth(position, count, matrix, Model.Type->BirthRules[index]);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcBangerBirthRule *rule = type->BirthRules[index];
		rule->SetColorBirth(oldBirth);
		rule->SetColorDeath(oldDeath);
		rule->ComputeColor();
	}
}

// 0x00475350
// A first draft: the calculations are complete, but the registers and the stack differ.
void mcBanger::AddParticles(int index, float strength)
{
	const mcBangerType *type = Model.Type;
	Matrix34 start;
	const Matrix34 *matrix;
	if (type->BirthRules[index]->InheritMatrix) {
		matrix = &Matrix;
	} else {
		// where it stood, without its rotation
		start.d.x = Unknown44;
		start.d.y = Unknown42 * 0.01f - 200.0f;
		start.d.z = Unknown48;
		start.a.Set(1.0f, 0.0f, 0.0f);
		start.b.Set(0.0f, 1.0f, 0.0f);
		start.c.Set(0.0f, 0.0f, 1.0f);
		matrix = &start;
	}
	float rate = type->BirthRules[index]->EmitRate;
	if (type->BirthRules[index]->ImpactStrengthAffectsSpawnRate)
		rate *= strength;
	int count = ScaleParticleCount((int)rate);
	Vector3 position;
	position = type->BirthRules[index]->GetPosition();
	position.Dot(*matrix);
	if (type->ParticleSound && !type->ParticleSound->IsPlaying())
		type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);

	Vector4 oldBirth(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 oldDeath(0.0f, 0.0f, 0.0f, 0.0f);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcLight *lights[2];
		lights[0] = 0;
		Vector4 ambient;
		ambient.Set(LEVEL->Ambient);
		LEVEL->FindLights(position, lights, 2);
		float radius = LEVEL->LightRadius;
		float falloff = 1.0f / (radius * radius);
		float intensity = LEVEL->LightIntensity * 0.02f;
		bool lit = false;
		if (lights[0]) {
			float amount = 1.0f - lights[0]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				lit = true;
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[0]->Type->Color;
				lightColor.Scale(amount * lights[0]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		if (lights[1]) {
			float amount = 1.0f - lights[1]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				lit = true;
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[1]->Type->Color;
				lightColor.Scale(amount * lights[1]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		Vector4 color;
		color = lit ? ambient : LEVEL->Ambient;
		color.Set(color.x * 1.5f, color.y * 1.5f, color.z * 1.5f, color.w);
		if (color.x > 1.0f)
			color.x = 1.0f;
		if (color.y > 1.0f)
			color.y = 1.0f;
		if (color.z > 1.0f)
			color.z = 1.0f;

		mcBangerBirthRule *rule = type->BirthRules[index];
		float emissive = rule->Emissive;
		color.x += (1.0f - color.x) * emissive;
		color.y += (1.0f - color.y) * emissive;
		color.z += (1.0f - color.z) * emissive;
		color.w += (1.0f - color.w) * emissive;
		oldBirth = rule->GetColorBirth();
		oldDeath = rule->GetColorDeath();
		Vector4 birth;
		birth.Set(color.x, color.y, color.z, oldBirth.w);
		Vector4 death;
		death.Set(color.x, color.y, color.z, oldDeath.w);
		rule->SetColorBirth(birth);
		rule->SetColorDeath(death);
		rule->ComputeColor();
	}
	BANGERPTX->Birth(position, count, *matrix, Model.Type->BirthRules[index]);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcBangerBirthRule *rule = type->BirthRules[index];
		rule->SetColorBirth(oldBirth);
		rule->SetColorDeath(oldDeath);
		rule->ComputeColor();
	}
}

// 0x00473F40
// This one is exact as soon as something calls it: its callers are all in this file.
static int ScaleParticleCount(int count)
{
	if (count > 2) {
		int divisor = 0;
		if (CurrentRace.Unknown159)
			divisor = 1;
		if (LEVEL->FUN_00518000())
			divisor += 2;
		int scaled = count / (CurrentRace.NumViews + divisor);
		if (scaled < 1)
			scaled = 1;
		return scaled;
	}
	return count;
}

// 0x004762B0
// Only the order of the products in y and z of the turned offset differs.
void mcBanger::Init(const char *name, mcBangerType *type)
{
	Model.Init(LEVEL->PropFolder, type, name);
	if (!Model.Type->Animated) {
		Unknown0E = type->NumParts;
		if (Unknown0E) {
#line 385
			Parts = NEW mcBangerPart[Unknown0E];
			for (int i = 0; i < Unknown0E; i++) {
				Parts[i].Prop.InitPart(LEVEL->PropFolder, type->Parts[i]->GetName());
				Parts[i].Offset = type->Parts[i]->GetOffset();
				Parts[i].Matrix.Set(Matrix);
				Vector3 position;
				Parts[i].Matrix.Transform(Parts[i].Offset, position);
				Parts[i].Matrix.d.Set(position);
				Parts[i].Prop.SetMatrix(&Parts[i].Matrix, false);
				phArchetype *archetype = mcArchetypeBreak::Get(type->Parts[i]->GetName());
				if (!archetype) {
#line 404
					archetype = NEW phArchetypePhys;
					archetype->SetBound(NEW phBoundSphere(1.0f));
					archetype->SetMass(10.0f);
					archetype->SetAngInertia(Vector3(10.0f, 10.0f, 10.0f));
					Errorf("Can't find bound file: %s", type->Parts[i]->GetName());
				}
				archetype->SetTypeFlags(0x200, true);
				archetype->SetTypeFlags(0x8000, true);
				archetype->SetIncludeFlags(4, false);
				archetype->SetIncludeFlags(0x4000, true);
				Parts[i].SetArchetype(archetype);
			}
		}
	} else {
#line 429
		Animation = NEW mcBangerAnimation;
		Animation->Init(this, Model.Type->RefCount);
		Matrix.Set(*Animation->Matrices);
	}

	if (Model.GetType()->HasEffect(mcBangerType::GLASS))
		GLASSMGR->Add(this);

	Matrix34 matrix;
	matrix.Set(Matrix);
	Unknown44 = matrix.d.x;
	Unknown42 = (unsigned short)((matrix.d.y + 200.0f) * 100.0f);
	Unknown48 = matrix.d.z;
	Vector3 angles;
	angles = matrix.GetEulers("zxy");
	Unknown4C = FUN_0060d500(angles);

	SetArchetype(mcArchetypeBreak::Get(Model.GetName()));
	if (!Archetype) {
		Errorf("mcBanger::Init(): Archetype %s not found", Model.GetName());
		return;
	}
	if (!Archetype->Bound) {
		Errorf("mcBanger::Init(): Archetype %s bound is null", Model.GetName());
		return;
	}
	Archetype->SetTypeFlags(0x200, true);
	if (!Model.GetType()->HasEffect(mcBangerType::EXPLOSION))
		Archetype->SetTypeFlags(0x8000, true);
	Archetype->SetIncludeFlags(4, false);
	Archetype->SetIncludeFlags(0x4000, true);
	PHLEVEL->AddStaticObject(this, false);

	char trafficLight[] = "_prop_trafficlight";
	char stopSign[] = "_prop_sign_stop";
	if (!strncmp(Model.GetName() + 1, trafficLight, strlen(trafficLight))
		|| !strncmp(Model.GetName() + 1, stopSign, strlen(stopSign)))
	{
		aiTrafficLight *light = aiTrafficLightMgr::GetInstance()->FindNearest(Matrix.d);
		light->SetAssociatedBanger(this);
	}
}
