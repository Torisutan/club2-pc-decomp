// 10 variants: retail puts the result of the comparison in dl, ours in al
// Round 7: 4 more variants without effect.
// 0x004D5FE0
void mcGearShiftSound::SetGear(int gear)
{
	int last = Gear;
	Gear = gear;
	if (gear != last && gear >= vehTransmission::GEAR_FIRST) {
		Up = last < Gear;
		Shifted = true;
	}
}

// 10 variants: retail shares the stack slots of start and end with the intersection; order of one float addition and of two
// products. Round 8, 7 more variants (Lerp for ratio and RPM, other scopes and inlines for the probe): frame 0x6C, retail 0x54; 60 lines
// differ. First difference after the frame: retail adds average and pops it afterwards.
// 0x004D7550
void mcCarAudio::Update()
{
	const Vector3 &position = Car->GetPosition();
	vehEngine *engine = Car->GetSim()->Engine;
	float torque = engine->Torque;
	float rpm = engine->CurrentRPM;
	float stress = (torque - NoStressTorque) / (MidStressTorque - NoStressTorque);
	float highStress = 0.0f;
	if (stress > 1.0f)
		highStress = Clamp((torque - MidStressTorque) / (FullStressTorque - MidStressTorque), 0.0f, 1.0f);
	if (stress < 0.0f)
		stress = 0.0f;
	else if (stress > 1.0f)
		stress = 1.0f;
	stress += highStress;
	if (stress > Stress)
		Stress = stress;
	else
		Stress = (stress - Stress) * 0.15f + Stress;

	engine = Car->GetSim()->Engine;
	float idle = engine->IdleRPM * 1.05f;
	float ratio = (rpm - idle) / (engine->MaxRPM - idle);
	if (ratio < 0.0f)
		ratio = 0.0f;
	ratio = powf(ratio, RPMCurve);
	float throttle = engine->ThrottleInput;
	if (throttle > Throttle)
		Throttle = throttle;
	else
		Throttle = (throttle - Throttle) * 0.15f + Throttle;
	float average = (ratio + Throttle) * 0.5f;
	average += (ratio - average) * ratio;
	ratio = average;
	ratio *= Clamp((Car->GetSim()->Speed - 20.0f) * 0.025f, 0.0f, 1.0f) * 0.15f + 0.85f;
	float rate = ratio * (1.0f / 0.75f);
	if (rate > 1.0f)
		RPM = ratio;
	else
		RPM += (rate * 0.95f + 0.05f) * (ratio - RPM);
	Unstressed.SetRPM(RPM);
	Stressed.SetRPM(RPM);
	MidStressed.SetRPM(RPM);
	GearShift.SetRPM(RPM);

	// The engine gets quieter in the high gears.
	vehTransmission *transmission = Car->GetSim()->Transmission;
	if (!transmission->Disengaged && transmission->CurrentGear >= 4 && VolumeDrop > VolDropMinVol)
		VolumeDrop -= (1.0f - VolDropMinVol) / VolDropTime * datTimeManager::GetSeconds();
	else
		VolumeDrop += (1.0f - VolumeDrop) * 0.2f;

	float unstressedVolume;
	float stressedVolume;
	if (RPM < 0.1f) {
		unstressedVolume = 1.0f - RPM * 5.0f;
		stressedVolume = 0.5f;
	} else {
		unstressedVolume = 0.6f;
		stressedVolume = (RPM - 0.1f) * (0.5f / 0.9f) + 0.5f;
	}
	float volume = (Throttle * 0.2f + 0.8f) * Volume;
	CurrentVolume = volume;
	if (Stress < 1.0f) {
		float high = stressedVolume * volume * Stress;
		float low = (1.0f - Stress) * volume * unstressedVolume;
		Unstressed.Volume = low;
		Stressed.Volume = high;
		GearShift.SetEngineVolume(low, high);
		MidStressed.Volume = 0.0f;
	} else {
		float t = (Stress - 1.0f) * VolumeDrop;
		Unstressed.Volume = 0.0f;
		Stressed.Volume = (1.0f - t * 0.5f) * volume * stressedVolume;
		MidStressed.Volume = t * ((1.5f - stressedVolume) * volume);
		stressedVolume *= volume;
		GearShift.SetEngineVolume(0.0f, stressedVolume);
	}

	const Vector3 &velocity = Car->GetSim()->Collider->InertialCS->Velocity;
	float speed = velocity.Mag();
	if (BackfireSound) {
		if (Throttle > 0.9f) {
			BackfireHeat += Throttle;
			if (BackfireHeat > 100.0f)
				BackfireHeat = 100.0f;
			BackfireDelay = -1.0f;
			BackfireTime = 0.0f;
		} else if (BackfireTime < 0.75f) {
			BackfireTime += datTimeManager::GetSeconds();
		} else if (BackfireHeat > 25.0f && speed > 10.0f) {
			if (BackfireDelay < 0.0f) {
				BackfireDelay = Random.frand(0.0f, 0.2f) + BackfireHeat * 0.002f;
				BackfireHeat -= BackfireDelay * 40.0f;
				BackfireSound->SetFrequency(Random.frand(0.85f, 1.0f) - BackfireHeat * 0.001f);
				float backfireVolume = (ratio + 1.0f) * 0.5f;
				BackfireSound->SetVolume(backfireVolume * Volume);
				BackfireSound->PlayAt(position, Group);
			} else {
				BackfireDelay -= datTimeManager::GetSeconds();
			}
		}
	}

	Unstressed.SetPosition(position);
	Unstressed.Update();
	Stressed.SetPosition(position);
	Stressed.Update();
	MidStressed.SetPosition(position);
	MidStressed.Update();

	for (int i = 0; i < Car->GetSim()->WheelCount; i++) {
		float suspension = Car->GetSim()->Wheels[i].SuspensionRate;
		suspension /= Car->GetSim()->Wheels[i].SuspensionExtent + Car->GetSim()->Wheels[i].SuspensionLimit;
		WheelSound.SetWheel(i, Car->GetSim()->Wheels[i].Slip, Car->GetSim()->Wheels[i].LongVelocity, Car->GetSim()->Wheels[i].SlipVelocity, Car->GetSim()->Wheels[i].Material, Car->GetSim()->Wheels[i].OnGround,
			suspension);
	}
	WheelSound.SetInWater(Car->GetSim()->Fluid->IsActive());
	WheelSound.SetVelocity(velocity);
	WheelSound.SetBurnout(Car->GetSim()->GetBurnout());
	WheelSound.Update(position, velocity, Group);
	Unknown084 = 0.0f;
	if (WheelSound.GetNumOnGround() == 0) {
		phSegment probe;
		{
			Vector3 start;
			start = Car->GetPosition();
			Vector3 end;
			end = Car->GetPosition();
			end.y -= 3.0f;
			probe.Set(start, end);
		}
		bool hit;
		{
			phIntersection ground;
			hit = PHLEVEL->TestSegment(&probe, &ground, Car, 0x11);
		}
		if (!hit) {
			if (Player & 0x80)
				AUDIOMGR->FUN_0052b270(Player & 0x7F);
			else
				AUDIOMGR->FUN_0052b260(Player);
		}
	}

	ImpactSound.SetPosition(position);
	ImpactSound.SetVelocity(velocity);
	ImpactSound.Update();
	if (BoostSound) {
		if (Boost >= 0) {
			BoostSound->PlayNext(Boost);
			BoostSound->PlayAt(position, AUDIOMGR->HudGroup);
			Boost = -1;
		} else {
			BoostSound->SetPosition(position);
		}
	}
	if (PickupSound) {
		if (Pickup != -1) {
			PickupSound->PlayNext(Pickup);
			PickupSound->PlayAt(position, Group);
			Pickup = -1;
		} else {
			PickupSound->SetPosition(position);
		}
	}
	if (GunSounds) {
		if (GunFires) {
			GunSounds[0].SetPosition(position);
			if (GunSounds[0].IsIdle())
				GunSounds[0].Play();
			GunFires = false;
		} else if (!GunSounds[0].IsIdle()) {
			GunSounds[0].Stop();
			GunSounds[1].Play();
		}
		GunSounds[1].SetPosition(position);
	}
	if (Unknown080)
		Unknown080->SetPosition(position);
	Horn.SetPosition(position);
	Horn.Update();
	GearShift.SetPosition(position);
	transmission = Car->GetSim()->Transmission;
	if (transmission->ShiftDirection)
		GearShift.SetGear(transmission->CurrentGear);
	GearShift.Update();
	if (Fire) {
		Fire->SetPosition(position);
		Fire->On = Car->GetDamage()->IsBurning();
		Fire->Update();
	}
	if (Wind) {
		Wind->SetPosition(position);
		Wind->SetSpeed(speed);
		Wind->Update();
	}
	if (PowerupSound) {
		PowerupSound->SetPosition(position);
		PowerupSound->Update();
	}
	if (Siren) {
		Siren->SetPosition(position);
		Siren->Update();
	}
}
