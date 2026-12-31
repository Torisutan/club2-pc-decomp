// Functions of src/mceffects/mcrain.cpp that are not exact yet. The variables are in that file.
// mcRain::Update (0x0050DC50, 6,304 bytes) is not written yet. It looks for a roof above the camera (up to three tests with
// LEVEL's segment test, flags 0x11), finds the ground at five points around it (flags 0x1F), copies those polygons into Grounds,
// starts new drops, sets the volume of the sound, turns the wind (three static floats, 0x006B1508), moves the drops and calls
// UpdateSplashes.
#include "../../src/mceffects/mcrain.cpp"

// 22 lines of the comparison differ, 15 variants: in the exe the product with a.x comes before the counter of the random numbers is stored,
// and the first temporary vector shares its place with another one.
// 0x0050CE80
void mcRain::UpdateSplashes(const Vector3 &position, const Matrix34 &matrix, float speed, bool active, const Ground *grounds)
{
	Vector3 move;
	move.Scale(Wind, datTimeManager::GetSeconds());
	Vector3 wind;
	wind.Scale(move, 0.25f);
	float alphaStep = datTimeManager::GetSeconds() * SplashAlphaRate;
	if (!Covered && active) {
		float rate = SplashRate;
		rate /= CurrentRace.NumViews;
		for (int i = 0; i < datTimeManager::GetSeconds() * rate * Amount * 30.0f; i++) {
			float x = LocalRandom.frand(2.0f);
			float z = LocalRandom.frand(2.0f);
			Vector3 point = matrix.a * (x * EmitRadius) + matrix.c * (z * EmitRadius);
			bool found = false;
			point.Add(matrix.d);
			for (int j = 0; j < NumGrounds; j++) {
				if (grounds[j].Type == Ground::TYPE_TRIANGLE || grounds[j].Type == Ground::TYPE_QUAD) {
					float height;
					if (IsAboveGround(grounds[j], point, height) && height < 0.5f)
						found = true;
				}
			}
			if (found) {
				Splashes[NextSplash].Position = point;
				Splashes[NextSplash].Size = SplashStartSize;
				Splashes[NextSplash].Alpha = SplashStartAlpha;
				if (++NextSplash >= NumSplashes)
					NextSplash = 0;
			}
		}
	}
	for (int i = 0; i < NumSplashes; i++) {
		Splashes[i].Alpha += alphaStep;
		Splashes[i].Alpha = Clamp(Splashes[i].Alpha, 0.0f, 1.0f);
		Vector3 offset;
		matrix.Transform3x3(wind, offset);
		Splashes[i].Position += offset;
		Splashes[i].Size += (SplashEndSize - Splashes[i].Size) * SplashSizeRate;
	}
}
