// Functions of src/mceffects/exhaust.cpp that are not exact yet.
#include "../../src/mceffects/exhaust.cpp"

// 18 lines, about 40 variants, same length and frame. z as a local variable and a reference to Color (26 without it) brought the last
// progress. Left: the exe loads GlowColorStart.w before Color.w, and fade first for y and z (also for the second color). The order of the
// factors in the source changes nothing, two references neither.
// 0x00513570
void mcExhaust::Update()
{
	if (Time > 0.0f) {
		TargetSize = TargetSize > 1.0f ? TargetSize - datTimeManager::GetSeconds() * 5.0f : CarSim->Throttle;
		float noise = LocalRandom.frand(2.0f);
		TargetSize += noise * 0.1f;
		Time -= datTimeManager::GetSeconds();
		if (Time < 0.0f) {
			Size.Set(0.0f, 0.0f, 0.0f);
			Time = 0.0f;
		}
	} else {
		TargetSize = 0.0f;
	}
	if (AlwaysOn) {
		TargetSize = 1.0f;
		float noise = LocalRandom.frand(2.0f);
		TargetSize += noise * 0.1f;
	}

	Vector3 target(TargetSize, TargetSize, TargetSize);
	Size = Size + (target - Size) * 0.4f;
	if (Size.Mag2() < 0.005f)
		Size.Set(0.0f, 0.0f, 0.0f);

	for (int i = 0; i < NumGlowDots; i++) {
		float t = (float)i / NumGlowDots;
		float fade = 1.0f - t;
		const Vector4 &color = Color;
		Colors[i] = PackColor(color.x * GlowColorStart.x * fade, color.y * GlowColorStart.y * fade, color.z * GlowColorStart.z * fade,
			color.w * GlowColorStart.w * fade);
		float z = -t * GlowSpacing;
		Dots[i].Position.Set(0.0f, 0.0f, z + DotOffset);
		Dots[i].Size = Lerp(t, GlowStartSize, GlowEndSize) * Size.x;
		Dots[i].Color = PackColor(color.x * GlowColorStart.x * fade, color.y * GlowColorStart.y * fade, color.z * GlowColorStart.z * fade,
			color.w * GlowColorStart.w * fade);
		DotFrames[i].Angle = 0;
		DotFrames[i].Frame = 0;
	}
}
