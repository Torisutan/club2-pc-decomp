// Two functions of src/age/snd_control/control3d.cpp. UpdateSound is exact, but only in one file with ComputeSound: the
// compiler uses which registers that function leaves alone.
#include "snd_control/control3d.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"

// In m/s.
static const float SpeedOfSound = 330.0f;

// Differs only in two sums (24 lines): retail adds the x product last in side, and starts with the x square in lastDistance.
// The pan is -1 to 1 from left to right in front of the listener, and up to 3 behind.
// Round 8: DotProduct leaves 6 lines, all in side: retail adds y, z, x, this y, x, z. 9 variants.
// 0x005D5D00
void snd3DControl::ComputeSound(const sndListener &listener, const Vector3 &position, float *volume, float *pan)
{
	float distance = sqrtf(listener.Position.Dist2(position));
	float clamped = Min(Max(distance, InnerRadius), OuterRadius);
	*volume = 1.0f / ((clamped - InnerRadius) / InnerRadius + 1.0f);
	float ratio = InnerRadius / clamped;
	*volume = ratio * ratio;

	int mode = Flags & PanMode;
	if (mode == PanCenter) {
		*pan = 0.0f;
	} else if (mode == PanRandom) {
		*pan = LocalRandom.irand() * (1.0f / 32768.0f);
	} else {
		Vector3 direction;
		direction.Subtract(position, listener.Matrix.d);
		float scale = 1.0f / distance;
		direction.Scale(scale);
		float side = direction.DotProduct(listener.Matrix.a);
		*pan = side;
		if (mode == PanHalf) {
			*pan = side * 0.5f;
		} else {
			if (direction.z * listener.Matrix.a.x - direction.x * listener.Matrix.a.z > 0.0f)
				*pan = 2.0f - side;
		}
	}

	if ((Flags & Doppler) && !listener.Moved) {
		float lastDistance = sqrtf(listener.LastPosition.Dist2(LastPosition));
		float scale;
		if (Flags & DopplerDistance) {
			if (distance < lastDistance)
				scale = distance / OuterRadius + 1.0f;
			else
				scale = 1.0f - distance / OuterRadius * 0.5f;
		} else {
			float factor = datTimeManager::GetInvSeconds() * DopplerFactor;
			if (Flags & DopplerWeak)
				factor *= 0.5f;
			else if (Flags & DopplerStrong)
				factor += factor;
			scale = SpeedOfSound / ((distance - lastDistance) * factor + SpeedOfSound);
		}
		scale = Clamp(scale, 0.125f, 4.0f);

		if (fabs(DopplerScale - scale) > 0.001f) {
			DopplerScale = scale;
			Changes |= FrequencyChanged;
		}
	}
}

// Round 7 (7 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x005D6280
void snd3DControl::UpdateSound()
{
	if (ListenerCount == 0)
		Listeners[0].Reset();

	sndListener *listener = &Listeners[0];
	float distance = Position.Dist2(listener->Position);
	Listener = 0;
	for (int i = 1; i < ListenerCount; i++) {
		float d = Position.Dist2(Listeners[i].Position);
		if (d < distance) {
			distance = d;
			listener = &Listeners[i];
			Listener = i;
		}
	}

	float volume = 0.0f;
	float pan = 0.0f;
	if (distance > OuterRadius2) {
		volume = 0.0f;
		pan = 0.0f;
	} else {
		ComputeSound(*listener, Position, &volume, &pan);
	}

	if (volume != DistanceVolume) {
		DistanceVolume = volume;
		Changes |= VolumeChanged;
	}
	if (!HardwarePositional) {
		if (pan < -1.0f)
			pan = -1.0f;
		else if (pan > 3.0f)
			pan = 3.0f;
		if (pan < Pan - 0.02f || pan > Pan + 0.02f)
			SetPan(pan);
	}
}
