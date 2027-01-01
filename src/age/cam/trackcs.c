#include "cam/trackcs.h"
#include "core/new.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "ph/collider.h"
#include "ph/inst.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/mathutil.h"
#include "vehicle/aero.h"
#include "vehicle/sim.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"

// 0x00579FE0
camTrackCS::~camTrackCS()
{
	delete Swing;
}

// 0x0057A000
void camTrackCS::AfterLoad()
{
	CameraNear = 0.5f;
	AppXZPos = GetMaxAppXZPos();
}

// 0x0057A020
void camTrackCS::Reset()
{
	Resetting = 1;
	Unknown18C = 0;
	Camera.Set(Goal);
	Unknown104 = 0;
	ReverseTime = 0.0f;
	Reversing = false;
	ReverseSide = 1.0f;
	JoltTime = 0.0f;
	HitFrames = 0;
}

// 0x0057A0B0
void camTrackCS::UpdateCar()
{
	Steering = Sim->GetSteering();
	Speed = Sim->GetSpeed();
	float seconds = datTimeManager::GetSeconds();

	if (ReverseOn == 1) {
		if (Sim->Transmission->CurrentGear == 0) {
			if (Sim->Handbrake > 0.5f)
				AppXZPos = 0.0f;
			if (!Reversing && Sim->Throttle >= 0.05f) {
				ReverseTime += seconds;
				if (ReverseTime >= RevDelay) {
					Reversing = true;
					ReverseSide = Steering > 0.1f ? -1.0f : 1.0f;
				}
			}
		} else {
			if (Reversing == true) {
				ReverseSide = Steering > 0.1f ? 1.0f : -1.0f;
				if (fabsf(Swing->Angles.y) > PI - 0.001f)
					Swing->Angles.y = ReverseSide * PI;
				Reversing = false;
			}
			ReverseTime = 0.0f;
		}
	} else
		Reversing = ReverseOn == -1;

	if (Target->b.y < 0.35f && TrackBreak == 1 || TrackBreak == 2) {
		OnGround = 0;
		Loose = 1;
		return;
	}

	float speed2 = Sim->GetICS()->AngMomentum.Mag2();
	int wheels = Sim->OnGround();
	if (wheels > (int)(Sim->WheelCount * 0.51f)) {
		GroundTime += seconds;
		if (GroundTime > 0.1f) {
			OnGround = 1;
			AirTime = 0.0f;
		}
	} else {
		AirTime += seconds;
		if (AirTime > 0.1f) {
			OnGround = 0;
			GroundTime = 0.0f;
		}
	}
	if (speed2 > 2250000.0f && !OnGround)
		Loose = 1;
	else
		Loose = 0;
}

// 0x0057A310
void camTrackCS::UpdateHill()
{
	if (HillLerp <= 0.0f || HillMax <= HillMin)
		return;

	float slope = 0.0f;
	int count = 0;
	for (int i = 0; i < Sim->WheelCount; i++) {
		if (Sim->Wheels[i].OnGround) {
			slope += Sim->Wheels[i].ContactMatrix.c.y;
			count++;
		}
	}
	if (count)
		slope /= count;

	if (Reversing || Offset.z < 0.0f)
		slope *= -1.0f;
	if (slope < 0.0f) {
		slope *= HillMin;
		if (slope > 0.9f)
			slope = 0.9f;
		Tilt.z = (1.0f - HillLerp) * Tilt.z - asinf(slope) * HillLerp;
	} else {
		slope *= HillMax;
		if (slope > 0.9f)
			slope = 0.9f;
		Tilt.z = asinf(slope) * HillLerp + (1.0f - HillLerp) * Tilt.z;
	}
}

// 0x0057A460
void camTrackCS::PreApproach()
{
	vehSim *sim = Sim;
	if (!sim || !AppAppOn)
		return;

	float rate = AppXZPos;
	float seconds = datTimeManager::GetSeconds();
	float slow = MinAppXZPos;
	float fast = MaxAppXZPos;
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

// 0x0057AA80
void camTrackCS::FileIO(datParser &parser)
{
	camAppCS::FileIO(parser);
	parser.AddValue("Offset", &Offset);
	parser.AddValue("CollideType", &CollideType);
	parser.AddValue("CollideHeight", &CollideHeight);
	parser.AddValue("MinMaxOn", &MinMaxOn);
	parser.AddValue("TrackBreak", &TrackBreak);
	parser.AddValue("MinAppXZPos", &MinAppXZPos);
	parser.AddValue("MaxAppXZPos", &MaxAppXZPos);
	parser.AddValue("MinSpeed", &MinSpeed);
	parser.AddValue("MaxSpeed", &MaxSpeed);
	parser.AddValue("AppInc", &AppInc);
	parser.AddValue("AppDec", &AppDec);
	parser.AddValue("MinHardSteer", &MinHardSteer);
	parser.AddValue("DriftDelay", &DriftDelay);
	parser.AddValue("VertOffset", &VertOffset);
	parser.AddValue("FrontRate", &FrontRate);
	parser.AddValue("RearRate", &RearRate);
	parser.AddValue("FlipDelay", &FlipDelay);
	parser.AddValue("SteerOn", &SteerOn);
	parser.AddValue("SteerMin", &SteerMin);
	parser.AddValue("SteerAmt", &SteerAmt);
	parser.AddValue("HillMin", &HillMin);
	parser.AddValue("HillMax", &HillMax);
	parser.AddValue("HillLerp", &HillLerp);
	parser.AddValue("ReverseOn", &ReverseOn);
	parser.AddValue("RevDelay", &RevDelay);
	parser.AddValue("RevOnApp", &RevOnApp);
	parser.AddValue("RevOffApp", &RevOffApp);
	parser.AddValue("JoltDuration", &JoltDuration);
	parser.AddValue("JoltAmplitude", &JoltAmplitude);
}

// Keeps the camera under the ceiling and above the ground at its new place, both looked for from its last height.
// 0x0057B4F0
void camTrackCS::MinMax(Matrix34 last)
{
	// Up from the last height, for a ceiling.
	phSegment segment;
	phIntersection intersection;
	segment.Set(Vector3(Camera.d.x, last.d.y, Camera.d.z), Vector3(Camera.d.x, last.d.y + 5.0f, Camera.d.z));
	int isLow = 0;
	int isHigh = 0;
	float low = 0.0f;
	float high = 0.0f;
	const phInst *inst = Sim->GetInst();
	if (PHLEVEL->TestSegment(&segment, &intersection, inst, CollideFlags) && intersection.Normal.y < 0.7f) {
		high = intersection.Position.y - 0.5f;
		isHigh = 1;
		segment.Set(Vector3(Camera.d.x, high, Camera.d.z), Vector3(Camera.d.x, last.d.y - 5.0f, Camera.d.z));
	} else
		segment.Set(Vector3(Camera.d.x, last.d.y, Camera.d.z), Vector3(Camera.d.x, last.d.y - 5.0f, Camera.d.z));

	// Down, for the ground.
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

// 0x0057B690
void camTrackCS::Update()
{
	if (Resetting) {
		Swing->Unknown00 = 0;
		Swing->Angles.Zero();
		Swing->Unknown14 = 0;
	}
	Matrix34 last;
	last.Set(Camera);
	UpdateCar();
	UpdateHill();
	UpdateTrack();
	PreApproach();
	int approachOn = ApproachOn;
	if (CollideType == 1 && HitFrames > 1)
		ApproachOn = 0;
	ApproachIt();
	ApproachOn = approachOn;
	if (MinMaxOn)
		MinMax(last);
	if (CollideType)
		Collide(Camera.d);
	UpdateJolt();
	if (Resetting)
		Resetting = 0;
	if (Unknown104) {
		Camera.Set(Goal);
		Unknown104 = 0;
	}
}
