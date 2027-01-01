// Functions of src/age/fx/birth.c that are not exact yet.

// The byte DAlpha is stored after fstp st(0) in retail and before it here, the only difference.
// Round 7 (10 variants): The byte DAlpha is stored on the other side of fstp st(0).
// Round 9 (5 more): Rotation before DAlpha or after DRotation, a local for the sum, the sum the other way round: 2 lines at best.
// 0x00579530
void asBirthRule::InitSpark(asSparkInfo *spark, fxParticles &particles, int index)
{
	particles.Positions[index].Flags = BirthFlags;
	RandomVector(spark->Velocity, Velocity, VelocityVar);
	spark->InvMass = 1.0f / (Mass + RandomSpread(MassVar));
	spark->Life = Life + RandomSpread(LifeVar);
	if (useSoftware)
		spark->Life *= 0.333f;
	spark->Drag = Drag + RandomSpread(DragVar);
	spark->Damp = Damp + RandomSpread(DampVar);
	spark->TexFrameStart = TexFrameStart;
	spark->TexFrameEnd = TexFrameEnd;
	if (BirthFlags & FLAG_ANIMATE)
		particles.Positions[index].TexFrame = TexFrameStart;
	else
		particles.Positions[index].TexFrame = RandomBetween(TexFrameStart, TexFrameEnd);
	particles.Positions[index].Radius = Radius + RandomSpread(RadiusVar);
	RandomVector(particles.Positions[index].Position, Position, PositionVar);
	spark->Color[0] = Color[0];
	spark->Color[1] = Color[1];
	spark->Color[2] = Color[2];
	spark->Color[3] = Color[3];
	particles.Positions[index].Color = PackColor(spark->Color[0], spark->Color[1], spark->Color[2], spark->Color[3]);
	spark->Gravity = Gravity;
	spark->DRadius = DRadius + RandomSpread(DRadiusVar);
	spark->DAlpha = DAlpha + RandomSpread(DAlphaVar);
	particles.Positions[index].Rotation = 0;
	spark->DRotation = DRotation + RandomSpread(DRotationVar);
	particles.Positions[index].Height = Height;
	if (OnSparkAdded)
		OnSparkAdded(spark, &particles.Positions[index]);
}
