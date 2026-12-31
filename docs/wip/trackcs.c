// Functions of src/age/cam/trackcs.c that are not exact yet.

// Only the order of a few instructions or registers differs.
// 0x00579D10
camTrackCS::camTrackCS()
{
	Sim = 0;
	GroundTime = 0.0f;
	AirTime = 0.0f;
	OnGround = 1;
	Unknown18C = 0;
	Loose = 0;
	Unknown104 = 1;
	Unknown190.Zero();
	Unknown19C = 0;
#line 28
	Swing = NEW camSwing;
	Tilt.Zero();
	Unknown1B0.Zero();
	Unknown1BC.Zero();
	Steering = Speed = Unknown1CC = 0.0f;
	HitFrames = 0;
	CollideFlags = 31;
	Unknown1E8.Zero();
	Unknown1F4.Zero();
	LastLookAt.Zero();
	Camera.Identity();
	CameraFOV = 60.0f;
	BlendTime = 1.2f;
	BlendGoal = 1.0f;
	CameraNear = 1.0f;
	CameraFar = 1600.0f;
	ApproachOn = 1;
	AppAppOn = 1;
	AppRot = 60.0f;
	AppRotMin = 0.01f;
	AppPosMin = 0.25f;
	AppXRot = 10.0f;
	AppYPos = 5.0f;
	AppApp = 0.7f;
	MinDist = 1.0f;
	MaxDist = 10.0f;
	LookAt = 1.0f;
	Resetting = 0;
	Offset.Set(0.0f, 1.9f, 7.7f);
	CollideType = 1;
	CollideHeight = 0.5f;
	MinMaxOn = 0;
	TrackBreak = 0;
	MinAppXZPos = 2.0f;
	MaxAppXZPos = 12.0f;
	MinSpeed = 5.0f;
	MaxSpeed = 35.0f;
	AppInc = 5.0f;
	AppDec = 10.0f;
	MinHardSteer = 0.8f;
	DriftDelay = 0.3f;
	VertOffset = 0.0f;
	SteerOn = 0;
	SteerMin = 0.5f;
	SteerAmt = 3.5f;
	FrontRate = 0.55f;
	RearRate = 0.5f;
	FlipDelay = 0.5f;
	HillMin = -0.8f;
	HillMax = 1.25f;
	HillLerp = 0.1f;
	ReverseOn = 0;
	RevDelay = 2.0f;
	RevOnApp = 2.0f;
	RevOffApp = 4.0f;
	Unknown20C = 0;
	Reversing = false;
	ReverseSide = 1.0f;
}

// 0x0057A460
void camTrackCS::PreApproach()
{
	vehSim *sim = Sim;
	if (!sim || !AppAppOn)
		return;

	float rate = AppXZPos;
	float slow = MinAppXZPos;
	float fast = MaxAppXZPos;
	float seconds = datTimeManager::GetSeconds();
	float goal;
	if (slow > 0.0f) {
		float amount = MaxSpeed != MinSpeed ? Ramp(Speed, MinSpeed, MaxSpeed) : 0.0f;
		goal = Lerp(amount, fast, slow);
		if (Loose || Unknown18C)
			goal = slow;
	} else
		goal = fast;
	if (sim->Aero->Scale < 1.0f)
		goal *= sim->Aero->Scale;
	if (HitFrames > 0)
		goal = fast;
	if (ReverseOn == 0 && sim->Transmission->CurrentGear == 0)
		goal = 20.0f;
	if (goal < rate)
		Approach(rate, goal, GetAppDec(), seconds);
	else if (goal > rate)
		Approach(rate, goal, GetAppInc(), seconds);
	AppXZPos = rate;
}
// Functions of src/age/cam/trackcs.c that are not exact yet.

// The stack frame is 12 bytes too large: the start of the segment stays in memory.
// 0x0057B4F0
void camTrackCS::MinMax(Matrix34 last)
{
	float high = 0.0f;
	float low = 0.0f;
	int isHigh = 0;
	int isLow = 0;
	const phInst *inst = Sim->GetInst();

	// Up from the last height, for a ceiling.
	phSegment segment;
	phIntersection intersection;
	Vector3 start(Camera.d.x, last.d.y, Camera.d.z);
	segment.Set(start, Vector3(Camera.d.x, last.d.y + 5.0f, Camera.d.z));
	if (PHLEVEL->TestSegment(&segment, &intersection, inst, CollideFlags) && intersection.Normal.y < 0.7f) {
		high = intersection.Position.y - 0.5f;
		isHigh = 1;
		start.Set(Camera.d.x, high, Camera.d.z);
	} else
		start.Set(Camera.d.x, last.d.y, Camera.d.z);

	// Down, for the ground.
	segment.Set(start, Vector3(Camera.d.x, last.d.y - 5.0f, Camera.d.z));
	if (PHLEVEL->TestSegment(&segment, &intersection, inst, CollideFlags) && intersection.Normal.y > 0.7f) {
		low = intersection.Position.y + 0.5f;
		isLow = 1;
	}

	if (isHigh && isLow && high < low)
		return;
	if (isHigh && Camera.d.y > high)
		Camera.d.y = high;
	if (isLow && Camera.d.y < low)
		Camera.d.y = low;
}
