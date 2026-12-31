// Functions of src/mceffects/exhaust.cpp that are not exact yet.
#include "../../src/mceffects/exhaust.cpp"

// 16 variants. Same length. The factors of the colours are loaded in another order (Color before GlowColorStart), the product
// for z is subtracted and not changed in sign and added, and one load stands an instruction later.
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
		Colors[i] = PackColor(Color.x * GlowColorStart.x * fade, Color.y * GlowColorStart.y * fade, Color.z * GlowColorStart.z * fade,
			Color.w * GlowColorStart.w * fade);
		Dots[i].Position.Set(0.0f, 0.0f, -t * GlowSpacing + DotOffset);
		Dots[i].Size = Lerp(t, GlowStartSize, GlowEndSize) * Size.x;
		Dots[i].Color = PackColor(Color.x * GlowColorStart.x * fade, Color.y * GlowColorStart.y * fade, Color.z * GlowColorStart.z * fade,
			Color.w * GlowColorStart.w * fade);
		DotFrames[i].Angle = 0;
		DotFrames[i].Frame = 0;
	}
}
