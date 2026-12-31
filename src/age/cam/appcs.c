#include "cam/appcs.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"

// 0x0057D0B0
camAppCS::camAppCS()
{
	PositionRate.Set(0.0f, 0.0f, 0.0f);
	RotateRate.Set(0.0f, 0.0f, 0.0f);
	TrackTo.Set(0.0f, 0.0f, 0.0f);
	Target = 0;
	ApproachOn = 0;
	AppAppOn = 0;
	AppXZPos = 0.0f;
	MinDist = 0.0f;
	MaxDist = 0.0f;
	LookAbove = 0.0f;
	Resetting = 0;
	AppRot = 0.5f;
	AppXRot = 0.5f;
	AppRotMin = 0.5f;
	AppPosMin = 0.5f;
	AppYPos = 0.5f;
	AppApp = 0.1f;
	LookAt = 0.01f;
	TrackTo.Set(0.0f, 0.8f, 0.0f);
}

// 0x0057D180
camAppCS::~camAppCS()
{
}

// 0x0057D190
void camAppCS::UpdateMaxDist()
{
	if (MaxDist < MinDist || Camera.d == LookAtPosition)
		return;

	if (Camera.d.Dist2(LookAtPosition) > MaxDist * MaxDist) {
		Vector3 offset = Camera.d - LookAtPosition;
		offset.Normalize();
		Camera.d = LookAtPosition + offset * MaxDist;
	}
	if (Camera.d.Dist2(LookAtPosition) < MinDist * MinDist) {
		Vector3 offset = Camera.d - LookAtPosition;
		offset.Normalize();
		Camera.d = LookAtPosition + offset * MinDist;
	}
}

// 0x0057D3A0
int camAppCS::DApproach(float &value, float goal, float minimum, float maximum, float &rate, float speed)
{
	float distance = fabsf(goal - value);
	if (minimum != 0.0f && distance <= minimum)
		minimum = distance / minimum * distance;
	else
		minimum = distance;
	if (maximum != 0.0f && distance > maximum)
		minimum = maximum;
	if (AppAppOn) {
		rate = Lerp(AppApp, rate, minimum);
		if (rate < 0.0f && minimum > 0.0f || rate > 0.0f && minimum < 0.0f) {
			minimum = 0.0f;
			rate = 0.0f;
		} else
			minimum = rate;
	}
	return Approach(value, goal, minimum, speed);
}

// 0x0057D4A0
void camAppCS::FileIO(datParser &parser)
{
	camBaseCS::FileIO(parser);
	parser.AddValue("ApproachOn", &ApproachOn);
	parser.AddValue("AppAppOn", &AppAppOn);
	parser.AddValue("AppRot", &AppRot);
	parser.AddValue("AppXRot", &AppXRot);
	parser.AddValue("AppYPos", &AppYPos);
	parser.AddValue("AppXZPos", &AppXZPos);
	parser.AddValue("AppApp", &AppApp);
	parser.AddValue("AppRotMin", &AppRotMin);
	parser.AddValue("AppPosMin", &AppPosMin);
	parser.AddValue("LookAbove", &LookAbove);
	parser.AddValue("TrackTo", &TrackTo);
	parser.AddValue("MaxDist", &MaxDist);
	parser.AddValue("MinDist", &MinDist);
	parser.AddValue("LookAt", &LookAt);
}

// 0x0057DC30
void camAppCS::ApproachIt()
{
	if (ApproachOn) {
		if (Resetting)
			Camera = Goal;
		else
			UpdateApproach();
	} else
		Camera.Set(Goal);
}
