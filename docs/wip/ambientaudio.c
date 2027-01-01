// Functions of ambientaudio.c that are not exact yet.
#include "../../src/mcai/ambientaudio.c"

extern float Unknown0069B69C;                            // the limit of the speed of all vehicles

// 10 variants. The code is the same, only the original keeps two dead stores of "speed" of the engine (a stack slot shared with "parallel"), so the slots are others.
// 0x004F1FF0
void aiAmbientVehicleSounds::Update()
{
	float hornLoudness = 0.0f;
	aiAmbientVehicle *vehicle = static_cast<aiAmbientVehicle *>(Vehicle->Virtual10());
	const aiAmbientVehicleType *type = vehicle->Type;
	if (!IsFadingOut && Volume < 1.0f) {
		Volume += datTimeManager::GetSeconds() * 2.0f;
		if (Volume > 1.0f)
			Volume = 1.0f;
	}

	if (!Listener) {
		if (Horn && Horn->sndControl::IsPlaying())
			Priority = 500.0f;
		else if (Drive && Drive->sndControl::IsPlaying())
			Priority = Drive->GetDistanceVolume() * 250.0f;
		else {
			Vehicle = 0;
			Priority = 0.0f;
			if (Skid && !Skid->IsIdle())
				Skid->Stop();
			return;
		}
		if (ImpactSound || Skid && Skid->sndControl::IsPlaying())
			Priority += 1000.0f;
	}

	const Vector3 &position = Vehicle->GetObstacleMatrix().d;
	if (Listener && Horn) {
		// it blows the horn at a car that comes towards it
		float speed = Listener->Velocity.Mag();
		if (speed > 0.01f) {
			float invSpeed = 1.0f / speed;
			Vector3 direction;
			direction.Scale(Listener->Velocity, invSpeed);
			Vector3 toVehicle = position;
			toVehicle.Subtract(Listener->Position);
			if (speed > 30.0f) {
				float ahead = toVehicle.FlatDot(Vehicle->GetObstacleMatrix().c);
				if (ahead > 0.0f) {
					const Vector3 &back = Vehicle->GetObstacleMatrix().c;
					if (ahead * ahead > (back.x * back.x * 0.9604f + back.z * back.z * 0.9604f) * toVehicle.FlatDot(toVehicle)) {
						float parallel = fabsf(direction.FlatDot(Vehicle->GetObstacleMatrix().c));
						Vector2 size;
						Vehicle->GetSize(size);
						if (fabsf(toVehicle.CrossY(direction)) < (1.0f - parallel) * size.y + size.x * parallel + 20.0f) {
							hornLoudness = 1.0f;
							HornTime = 2.0f;
							HornIndex = 0;
						}
					}
				}
			}
		}
	}
	if (HornTime > 0.0f) {
		HornTime -= datTimeManager::GetSeconds();
		if (HornTime <= 0.0f) {
			Horn->Stop();
			if (HornIndex) {
				if (HornIndex < aiAmbientVehicleType::NumHornTimes - 1 && type->HornTune1[HornIndex + 1] >= 0.0f) {
					HornTime = type->HornTune1[HornIndex + 1] - type->HornTune1[HornIndex];
					HornIndex++;
				} else {
					HornIndex = 0;
					HornTime = 60.0f;
				}
			}
		} else if (!Horn->sndControl::IsPlaying() && (hornLoudness != 0.0f || HornIndex & 1)) {
			Horn->SetRadius(8.0f, 40.0f);
			Horn->SetVolume(type->GetSoundHornVolume());
			Horn->SetPosition(position);
			Horn->Play();
		} else {
			Horn->SetPosition(position);
		}
		if (Horn->sndControl::IsPlaying()) {
			float reverb = 0.15f - Horn->GetDistanceVolume() * 0.15f;
			AUDIOMGR->SetReverb(0.01f, reverb, 4, -1, -1);
			Horn->SetReverb(reverb);
			Priority = 2000.0f;
		}
	}

	const aiAmbientCollider *collider = vehicle->Collider;
	if (collider) {
		float speed;
		if (collider->IsSkidding(type->NumWheels) && (speed = collider->InertialCS->Velocity.Mag()) > 1.0f) {
			float pitch = type->GetSoundSkidPitchScale() * speed;
			if (pitch > 1.0f)
				pitch = 1.0f;
			float frequency = Lerp(pitch, type->SoundSkidPitchMin, type->SoundSkidPitchMax);
			float volume = type->GetSoundSkidVolumeScale() * speed;
			if (volume > 1.0f)
				volume = 1.0f;
			Skid->SetVolume(Lerp(volume, type->SoundSkidVolumeMin, type->SoundSkidVolumeMax));
			Skid->SetFrequency(frequency);
			Skid->SetPosition(position);
			if (Skid->IsIdle())
				Skid->Play();
			Priority += 1000.0f;
		} else if (!Skid->IsIdle()) {
			Skid->Stop();
		}
	} else if (!Skid->IsIdle()) {
		Skid->Stop();
	}

	if (Drive) {
		if (vehicle->Damage >= aiAmbientVehicle::DAMAGE_WRECK) {
			Drive->Stop();
		} else {
			// the engine changes gear five times
			float speed = vehicle->Speed / Unknown0069B69C * 5.9f;
			float rev;
			if (speed < 0.0f) {
				speed = -speed;
				rev = speed;
			} else {
				float gear = (float)(int)speed;
				float part = speed - gear;
				float top = gear * 0.2f + 0.6f;
				float bottom = gear * 0.1f;
				if (part < 0.1f && gear != 0.0f) {
					top -= 0.2f;
					rev = (bottom - top) * part * 10.0f + top;
				} else {
					if (gear != 0.0f)
						part = (part - 0.1f) * (1.0f / 0.9f);
					rev = (top - bottom) * part + bottom;
				}
			}
			if (rev > 1.0f)
				rev = 1.0f;
			Drive->SetRadius(type->GetSoundDriveInnerRadius(), type->GetSoundDriveOuterRadius());
			float volume = rev > 0.5f ? 1.0f : rev + 0.5f;
			Drive->SetVolume(type->GetSoundDriveVolume() * Volume * volume);
			Drive->SetPosition(position);
			Drive->SetFrequency(Lerp(rev, type->SoundDriveDriveIdle, type->SoundDriveDriveFast));
			if (Drive->IsIdle())
				Drive->Play();
			Priority += Drive->GetDistanceVolume() * 1000.0f;
		}
	}

	if (Special1) {
		Special1->SetPosition(position);
		if (StartsSpecial) {
			if (type->Kind == aiAmbientVehicleType::KIND_BUS) {
				int which = LocalRandom.irand() & 3;
				if (Special1->IsIdle() && which == 0)
					Special1->Play();
				else if (Special2->IsIdle() && which == 1)
					Special2->Play();
			}
			StartsSpecial = false;
		}
	}

	if (ImpactSound) {
		ImpactSound->SetPosition(position);
		Vector3 origin(0.0f, 0.0f, 0.0f);
		Vector3 velocity;
		vehicle->GetLocalVelocity(origin, velocity);
		ImpactSound->SetVelocity(velocity);
		ImpactSound->Update();
		if (!ImpactSound->IsPlaying())
			ImpactSound = 0;
	}
	Listener = 0;
}
