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

// Whole, 344 instead of 347 instructions. Open: retail keeps "direction" in memory for the first goal although it loads x and y to the x87
// stack (as from a product with 1), and orders the arguments of TestSweptSphere differently. AddScaled in the first half is inlined in retail;
// here it is only a call, so it is written out. 10 variants. Needs cam/viewcs.h and gfx/viewport.h.
// Moves the camera in front of what hides the car. position: where the camera is now.
// 0x0057A5E0
void camTrackCS::Collide(Vector3 position)
{
	Vector3 direction;
	if (CollideType == 1) {
		if (HitFrames > 0)
			HitFrames--;
		float distance = LookAtPosition.Dist(Camera.d);
		direction.Subtract(Camera.d, LookAtPosition);
		direction.Normalize();
		// A sphere around the near side of the view.
		float x = View->Viewport->TanX * View->Viewport->NearClip + 0.075f;
		float y = View->Viewport->TanY * View->Viewport->NearClip + 0.075f;
		float radius = sqrtf(x * x + y * y);
		phIntersection intersection;
		if (PHLEVEL->TestSweptSphere(LookAtPosition, Camera.d, radius, &intersection, Sim->GetInst(), CollideFlags, true)
			&& intersection.Normal.Dot(direction) < -0.00001f) {
			HitFrames = 2;
			float t = (distance - intersection.Depth) / distance;
			if (0.0f <= t && t <= 1.0f)
				distance = t * distance;
				Camera.d.x = direction.x * distance + LookAtPosition.x;
				Camera.d.y = direction.y * distance + LookAtPosition.y;
				Camera.d.z = direction.z * distance + LookAtPosition.z;
		}
	} else if (CollideType == 2) {
		direction.Subtract(Camera.d, LookAtPosition);
		direction.Normalize();
		phSegment segment;
		segment.Set(LookAtPosition, Camera.d);
		phIntersection intersection;
		float seconds = datTimeManager::GetSeconds();
		if (PHLEVEL->TestSegment(&segment, &intersection, Sim->GetInst(), CollideFlags)
			&& segment.StartPos.Dist(segment.EndPos) * intersection.Distance > 2.0f) {
			HitFrames = 1;
			HitDist2 = LookAtPosition.Dist2(Camera.d);
			Vector3 offset;
			offset.Set(direction.x, direction.y, direction.z);
			Vector3 goal;
			goal.Subtract(intersection.Position, offset);
			float dist2 = LookAtPosition.Dist2(goal);
			if (dist2 < 50.0f) {
				goal.Scale(direction, dist2 * 0.02f);
				direction.Subtract(intersection.Position, goal);
				if (Resetting)
					position = direction;
				else
					position.Approach(direction, GetMaxDist(), seconds * 15.0f);
			} else {
				goal.Subtract(intersection.Position, direction);
				if (Resetting)
					position = goal;
				else
					position.Approach(goal, GetMinDist(), seconds * 15.0f);
			}
			Camera.d = position;
			Dist2 = LookAtPosition.Dist2(Camera.d);
			LookAbove *= Dist2 / HitDist2;
		} else if (HitFrames) {
			if (Dist2 < HitDist2 && !Resetting) {
				::Approach(Dist2, HitDist2, 30.0f, seconds);
				Camera.d.AddScaled(LookAtPosition, direction, sqrtf(Dist2));
			} else
				HitFrames = 0;
		}
	}
}

// Whole, 535 instead of 537 instructions, the rest the same but for 20 places that are the order of two instructions. Open: retail keeps
// Offset.y on the x87 stack for the first product and drops it, and loads it first in the sum for position.y. 10 variants.
// 0x0057AD90
void camTrackCS::UpdateTrack()
{
	if (!Target)
		return;

	LookAbove = Offset.y;
	LookAbove *= VertOffset;
	if (Reversing)
		LookAtPosition.Set(-TrackTo.x, -Sim->ModelOffset.y, -TrackTo.z);
	else
		LookAtPosition.Set(TrackTo.x, -Sim->ModelOffset.y, TrackTo.z);
	LookAtPosition.Dot(*Target);
	Unknown18C = 0;
	LookAtPosition.y = Sim->ModelOffset.y + TrackTo.y + LookAtPosition.y + LookAbove;
	LastLookAt = LookAtPosition;

	// Where the camera is to go.
	Vector3 position;
	{
		Vector3 side;
		side.Cross(YAXIS, Target->c);
		side.Normalize();
		Vector3 front;
		front.Cross(YAXIS, side);
		position = LookAtPosition + side * Offset.x - front * Offset.z;
	}
	position.y = Offset.y + position.y - LookAbove;
	if (ApproachOn && (!OnGround && Loose || Loose == 2)) {
		Loose = 1;
		Unknown18C = 1;
	}
	Unknown1E8 = position;
	Unknown1F4 = position;
	Goal.LookAt(Unknown1E8, LookAtPosition);

	// Looks back.
	float zoom = Swing->Angles.x;
	float yaw = Swing->Angles.y;
	float pitch;
	if (ReverseOn == 1) {
		if (Reversing)
			::Approach(yaw, ReverseSide * PI, GetRevOnApp(), datTimeManager::GetSeconds());
		else
			::Approach(yaw, 0.0f, GetRevOffApp(), datTimeManager::GetSeconds());
		pitch = Lerp(Ramp(fabsf(yaw), 0.0f, PI), Tilt.z, -Tilt.z);
		pitch += Swing->Angles.z;
		Swing->Angles.y = yaw;
	} else if (ReverseOn == -1) {
		yaw = Reversing ? PI : 0.0f;
		pitch = Swing->Angles.z + Lerp(Ramp(fabsf(yaw), 0.0f, PI), Tilt.z, -Tilt.z);
		Swing->Angles.y = yaw;
	} else
		pitch = Swing->Angles.z + Tilt.z;
	Vector3 side;
	side.Cross(YAXIS, Goal.c);
	if (zoom != 0.0f || yaw != 0.0f || pitch != 0.0f) {
		Goal.d.Subtract(LookAtPosition);
		if (pitch != 0.0f)
			Goal.RotateFull(side, -pitch);
		if (yaw != 0.0f)
			Goal.RotateFull(YAXIS, yaw);
		Goal.d.Add(LookAtPosition);
		if (zoom != 0.0f) {
			Vector3 delta;
			delta.Subtract(Goal.d, LookAtPosition);
			delta.Scale(zoom);
			Goal.d.Add(delta);
		}
	}

	// Turns away from what is in the way.
	const phInst *inst = Sim->GetInst();
	if (CollideHeight > 0.0f) {
		float radius = CollideHeight;
		int flags = CollideFlags & ~0xe;
		phIntersection intersection;
		Vector3 &camera = Goal.d;
		if (PHLEVEL->TestSphere(LookAtPosition, radius, &intersection, inst, flags)) {
			intersection.Depth = radius;
			yaw = atan2f(intersection.Normal.Dot(side) * intersection.Depth, radius) * 2.0f;
			pitch = atan2f(intersection.Normal.Dot(YAXIS) * intersection.Depth, radius) * 0.5f;
			yaw = Clamp(yaw, -PI / 4, PI / 4);
			camera.Subtract(LookAtPosition);
			if (pitch != 0.0f)
				Goal.RotateFull(side, -pitch);
			if (yaw != 0.0f)
				Goal.RotateFull(YAXIS, yaw);
			camera.Add(LookAtPosition);
			if (Goal.d.y < LookAtPosition.y)
				Goal.d.y = LookAtPosition.y;
		} else if (PHLEVEL->TestSweptSphere(LookAtPosition, camera, radius, &intersection, inst, flags, true)) {
			float distance = camera.Dist(LookAtPosition);
			pitch = atan2f(intersection.Normal.Dot(YAXIS) * intersection.Depth, distance) * 0.5f;
			yaw = Clamp(atan2f(intersection.Normal.Dot(side) * intersection.Depth, distance) * 2.0f, -PI / 4, PI / 4);
			camera.Subtract(LookAtPosition);
			if (pitch != 0.0f)
				Goal.RotateFull(side, -pitch);
			if (yaw != 0.0f)
				Goal.RotateFull(YAXIS, yaw);
			camera.Add(LookAtPosition);
			if (Goal.d.y < LookAtPosition.y)
				Goal.d.y = LookAtPosition.y;
		}
	}
}
