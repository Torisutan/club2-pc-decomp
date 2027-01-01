// Parts of src/mcgame/MovieDirector.cpp that are not exact yet. They were tested at their places in that file.

// SetCameraTimes: one instruction differs. Retail has "sar eax, 10h" in the random number, our code "shr eax, 10h".
// 9 variants were tried (forms of the random expression, inline functions round it).
// 0x0046FD90
void mcMovieDirector::SetCameraTimes()
{
	switch (Shot.MotionType) {
	case mcCameraShot::kFixedCamMotionType:
	case mcCameraShot::kFreeCamMotionType:
	case mcCameraShot::kFollowTargetMotionType:
		Timer.MinTime = LocalRandom.frand(2.5f, 3.6f);
		Timer.MaxTime = Timer.MinTime + 0.35f;
		break;
	case mcCameraShot::kRotationOnlyCamMotionType:
	case mcCameraShot::kPovCamMotionType:
		Timer.MinTime = 4.0f;
		Timer.MaxTime = 5.35f;
		break;
	default:
		Timer.MinTime = 3.3f;
		Timer.MaxTime = 5.0f;
		break;
	}
	if (ChangeNow == 1) {
		Timer.MinTime = 3.3f;
		Timer.MaxTime = 7.0f;
	}
}

// IsCameraBlocked: only registers differ (retail: this stays in ecx; CameraMan is loaded into ecx and PHLEVEL into eax).
// With a local copy of CameraMan inside a nested if only the second half differs. 10 variants were tried.
// 0x0046FED0
bool mcMovieDirector::IsCameraBlocked(bool ignoreCar) const
{
	phInst *ignore = 0;
	if (ignoreCar)
		ignore = Car->Sim->GetInst();
	int flags = CameraIncludeFlags;
	phIntersection intersection;
	if (Shot.MotionType != mcCameraShot::kPovCamMotionType && Shot.MotionType != mcCameraShot::kDollyCamMotionType &&
		PHLEVEL->TestSphere(CameraMan->GetPosition(), CameraRadius - 0.05f, &intersection, ignore, flags)) {
		Warningf("Change Camera : Almost Penetrating/ Too Close to Objects ");
		return true;
	}
	return false;
}

// StartSpecialCamera: the "lea ecx, start" for the call stands one instruction earlier in retail, before "fmul PI". 10 variants were tried.
// Round 7: 5 more variants without effect.
// 3 more (the length, the speed or the time as a named float): no change.
// 0x004704A0
bool mcMovieDirector::StartSpecialCamera()
{
	float radius;
	Vector3 position;
	SpecialCameraOn = true;
	if (NumSpecialCameras < MaxSpecialCameras && FindLargestSphere(position, radius)) {
		Vector3 start(position.x + radius, position.y, position.z + radius * 0.0f);
		Shot.Revolve.Set(position, start, radius * PI / (radius / Car->Sim->GetSpeed() * 2.0f));
		Shot.Revolve.Reverse = Timer.Reverse;
		Timer.Reverse = !Timer.Reverse;
		Shot.Position = Shot.Revolve.Position;
		Shot.MotionType = mcCameraShot::kRevolveCamMotionType;
		Shot.AutoZoom = false;
		UseShot();
		Freeze();
		NumSpecialCameras++;
		SpecialCameraAllowed = false;
		return true;
	}
	SpecialCameraOn = false;
	return false;
}

// StartFinishCamera: in end.Add the "fmul 0.3" stands a few instructions later than in retail. 10 variants were tried.
// Round 7: 8 more variants without effect (the factor as a direct expression, Set(a + b)).
// 2 more (the height as a named float): no change.
// 0x004705A0
void mcMovieDirector::StartFinishCamera()
{
	if (!HasFinish)
		return;

	mcCheckpoint *checkpoint = Finish.Checkpoint;
	Vector3 from = Finish.Car.d;
	if (Car->Gyro->RollSign) {
		from.AddScaled(Finish.Car.b, 0.5f);
		from.y += 1.0f;
	} else {
		from.AddScaled(Finish.Car.b, 2.0f);
	}
	phIntersection intersection;
	if (PHLEVEL->TestSphere(from, 1.0f, &intersection, Car->Sim->GetInst(), CameraIncludeFlags)) {
		from.AddScaled(intersection.Normal, intersection.Depth);
		Displayf("start of Finish Pt Got Sphere Tested ");
	}
	Vector3 to = checkpoint->Position;
	to.y += 1.0f;
	Vector3 position;
	if (ProbeLargeCamera(Car, position, from, to))
		position.Print(" The Finish Chk pt Got Probed ", true);

	Vector3 end = Finish.Car.d;
	end.Add(Vector3(2.0f, checkpoint->ArrowHeight * 0.3f, 2.0f));
	Vector3 above = position;
	Vector3 ground = position;
	above.y += 1.0f;
	Vector3 dollyStart;
	ProbeLargeCamera(Car, dollyStart, above, ground);
	Vector3 dollyEnd;
	ProbeLargeCamera(Car, dollyEnd, dollyStart, end);
	if (LocalRandom.frand() < 0.25f && dollyStart.Dist2(dollyEnd) > 3.0f) {
		Shot.MotionType = mcCameraShot::kDollyCamMotionType;
		Shot.Dolly.Set(dollyStart, dollyEnd);
		dollyStart.Print("Fin Dolly Start ", true);
		end.Print("oDollyEnd ", true);
		dollyEnd.Print("Probed Dolly End ", true);
	} else {
		Shot.Position = position;
		Shot.MotionType = mcCameraShot::kRotationOnlyCamMotionType;
	}
	UseShot();
	Shot.Position.Print("Created a Roatation Finish Camera ", true);
}
