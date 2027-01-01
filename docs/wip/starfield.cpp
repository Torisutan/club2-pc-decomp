// 10 variants: the loop counts with a pointer to Sprites[i].Color, retail with one to Sprites[i]; the registers after it follow from that
// Round 11, 14 more: with Position.Set() fewer lines, but the copy through a pointer of its own, as in the exe, is only there with =.
// 0x00525AE0
void mcStarfield::Init()
{
	rtHalton halton[3];
	halton[0].Init(1, 2);
	halton[1].Init(1, 3);
	halton[2].Init(1, 5);
	for (int i = 0; i < NUM_STARS; i++) {
		SampleSphere(halton[0].GetNum(), halton[1].GetNum(), Stars[i].Position);
		Stars[i].Position.Normalize();
		if (Stars[i].Position.y < 0.0f)
			Stars[i].Position.y *= -1.0f;
		Stars[i].Position.y *= 0.5f;
		Stars[i].Position.Normalize();
		Stars[i].Color.x = ((1.0f - powf(LocalRandom.frand(), 20.0f)) * 0.4f + 0.6f) * 0.3f;
		Stars[i].Color.y = ((1.0f - powf(LocalRandom.frand(), 20.0f)) * 0.4f + 0.6f) * 0.3f;
		Stars[i].Color.z = ((1.0f - powf(LocalRandom.frand(), 20.0f)) * 0.4f + 0.6f) * 0.3f;
		Stars[i].Color.w = 1.0f;
		Stars[i].Size = 0.0025f;
		unsigned int color = PackColor(Stars[i].Color.x, Stars[i].Color.y, Stars[i].Color.z);
		Sprites[i].Position = Stars[i].Position;
		Frames[i].Angle = 0;
		Frames[i].Frame = 0;
		Sprites[i].Color = color;
		Colors[i] = color;
		Sprites[i].Size = 0.0025f;
	}
	SizeMod = 1.0f;
	ColorMod.Set(1.0f);
	char name[64];
	formatf(name, sizeof(name), "%s_%s_%s", CurrentRace.GetCityName(), CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
	SetName(name);
	Load();
}
