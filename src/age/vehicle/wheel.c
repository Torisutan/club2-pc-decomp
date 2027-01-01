// Method names: Midtown Madness 2 linker map. Names of the members: see wheel.h.
#include "vehicle/wheel.h"
#include "vehicle/sim.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "ph/material.h"
#include "vector/mathutil.h"

#define GRAVITY 9.8f

// Our name. It is set elsewhere.
bool ShiftCenter;                                        // 0x006C5212
bool SuspensionStop;                                     // 0x006C5211, our name

// 0x0056E9F0
vehWheel::vehWheel()
{
	InertialCS = 0;
	CarSim = 0;
	Material = 0;
	NormalLoad = 5000.0f;
	SuspensionDampCoef = 0.1f;
	SuspensionFactor = 1.0f;
	SteeringLimit = 0.0f;
	SteeringOffset = 0.0f;
	CamberLimit = 0.0f;
	WobbleLimit = 0.0f;
	AxleLimit = 0.0f;
	HeightOffset = 0.0f;
	SuspensionLimit = 0.33f;
	SuspensionExtent = 0.33f;
	SuspensionClamp = 3.0f;
	TireDragCoefLat = 0.05f;
	TireDampCoefLat = 0.25f;
	TireDispLimitLat = 0.15f;
	TireDragCoefLong = 0.02f;
	TireDampCoefLong = 0.25f;
	TireDispLimitLong = 0.15f;
	Radius = 0.3f;
	Width = 0.1f;
	OptimumSlipPercent = 0.14f;
	StaticFric = 2.5f;
	SlidingFric = 2.2f;
	ProbeInnerSide = false;
	Center.Set(0.0f, 0.0f, 0.0f);
	InnerOffset = 0.0f;
	MaxBrakeTorque = 5000.0f;
	MaxHandbrakeTorque = 5000.0f;
	BrakeCoef = 1.0f;
	HandbrakeCoef = 1.0f;
	GroundEffect = 1.0f;
	Reset();
}

// 0x0056D150
vehWheel::~vehWheel()
{
}

// 0x0056D160
void vehWheel::Reset()
{
	SuspensionDisp = 0.0f;
	SuspensionRate = 0.0f;
	PushRate = 0.0f;
	RollingTorque = 0.0f;
	Unknown17C = 0.0f;
	CamberAngle = 0.0f;
	Rotation = 0.0f;
	SteeringAngle = 0.0f;
	BrakeTorque = 0.0f;
	AngVelocity = 0.0f;
	BumpDistance = 0.0f;
	TireDispLat = 0.0f;
	TireDispLong = 0.0f;
	SlipLat = 0.0f;
	SlipLong = 0.0f;
	TireForceLong = 0.0f;
	TireForceLat = 0.0f;
	SuspensionForce = 0.0f;
	ContactMatrix.Identity();
	Slip = 0.0f;
	Sliding = false;
	OnGround = false;
	Hit = false;
	ProbeInnerSide = false;
	Contact.Normal.Set(0.0f, 0.0f, 0.0f);
	Contact.Inst = 0;
	Bump = 0.0f;
	GroundFriction = 1.0f;
	GroundDrag = 0.0f;
	GroundDepth = 0.0f;
	GroundHeight = 0.0f;
	GroundWidth = 0.0f;
	LatVelocity = 0.0f;
	LongVelocity = 0.0f;
	VertVelocity = 0.0f;
	SlipVelocity = 0.0f;
}

// 0x0056ECA0
void vehWheel::Init(vehSim *carSim, const char *baseName, const char *name, phInertialCS *inertialCS)
{
	CarSim = carSim;
	InertialCS = inertialCS;

	Matrix34 pivot;
	GetPivot(pivot, baseName, name);
	Center = pivot.d;

	char fullName[64];
	formatf(fullName, sizeof(fullName), "%s_%s", baseName, name);
	phArchetype *archetype = phArchetypeMgr::GetInstance()->GetArchetype(fullName, true, 0, 1);
	if (archetype) {
		Vector3 min, max;
		min.Set(archetype->Bound->Min);
		max.Set(archetype->Bound->Max);
		Radius = fabsf((max.y - min.y) * 0.5f);
		Width = max.x - min.x;
	} else {
		Radius = Center.y;
		Width = 0.25f;
	}
	ComputeConstants();

	WheelMatrix.Identity3x3();
	WheelMatrix.d = Center;
	WheelMatrix.d.y += HeightOffset;
	WheelMatrix.Dot(CarSim->GetMatrix());
}

// The load that the wheel carries at rest, from the place of the center of gravity.
// 0x0056EAF0
void vehWheel::ComputeConstants()
{
	if (fabsf(Center.x) > Width)
		InnerOffset = Sign(Center.x) * Width * 0.5f;
	else
		InnerOffset = 0.0f;

	InvOptimumSlip2 = 1.0f / (OptimumSlipPercent * OptimumSlipPercent);

	float load;
	if (CarSim) {
		load = CarSim->GetInst()->Archetype->GetGravityScale() * CarSim->Collider->InertialCS->GetMass() * GRAVITY;
		float z = Center.z;
		if (ShiftCenter)
			z += CarSim->ModelOffset.z;
		load *= fabsf(z - -CarSim->CenterOfMass.z) / (2.0f * fabsf(z));
		float x = fabsf(Center.x);
		if (x > Width)
			load *= fabsf(CarSim->CenterOfMass.x + Center.x) / (2.0f * x);
	} else {
		load = CarSim->GetInst()->Archetype->GetGravityScale() * InertialCS->GetMass() * GRAVITY;
		float z = fabsf(Center.z);
		load *= z / (z + z);
		if (fabsf(Center.x) > 0.01f)
			load *= 0.5f;
	}
	SetNormalLoad(load);
}

// 0x0056D290
void vehWheel::SetNormalLoad(float load)
{
	NormalLoad = load;
	if (SuspensionFactor < 0.75f)
		SuspensionFactor = 0.75f;

	float inv = 1.0f / ((SuspensionLimit + SuspensionExtent) * SuspensionExtent);
	float scale = SuspensionFactor * SuspensionExtent + SuspensionLimit;
	float spring = scale * inv * load;
	SuspensionSpring = spring;
	if (fabsf(spring) > 0.000001f) {
		SuspensionStiffening = ((SuspensionFactor - 1.0f) * inv * load) / spring;
		SuspensionDamp = 2.0f * (sqrtf(spring * load) * SuspensionDampCoef);
	} else {
		SuspensionDamp = 0.0f;
		SuspensionStiffening = (SuspensionFactor - 1.0f) / scale;
	}

	float mass = -(NormalLoad / (CarSim->Collider->Inst->Archetype->GetGravityScale() * -GRAVITY));
	float doubleLoad = 2.0f * NormalLoad;
	TireSpringLong = doubleLoad / TireDispLimitLong;
	TireDampLong = 2.0f * (sqrtf(TireSpringLong * mass) * TireDampCoefLong);
	TireSpringLat = doubleLoad / TireDispLimitLat;
	TireDampLat = 2.0f * (sqrtf(TireSpringLat * mass) * TireDampCoefLat);

	float torque = StaticFric * Radius * NormalLoad;
	MaxBrakeTorque = torque * BrakeCoef;
	MaxHandbrakeTorque = torque * HandbrakeCoef;
}

// The friction at a slip. slipFraction becomes 0.5 at the optimum and 1 when the wheel slides.
// 0x0056D3F0
float vehWheel::ComputeFriction(float slip, float *slipFraction)
{
	slip = fabsf(slip);
	float sliding = SlidingFric * GroundFriction;
	float peak = StaticFric * GroundFriction;
	float friction = peak * (2.0f * OptimumSlipPercent - slip) * InvOptimumSlip2 * slip;
	if (slip > OptimumSlipPercent) {
		*slipFraction = (slip - OptimumSlipPercent) * 0.5f / (1.0f - OptimumSlipPercent) + 0.5f;
		return Max(friction, sliding);
	}
	*slipFraction = slip / OptimumSlipPercent * 0.5f;
	return friction;
}

// 0x0056D4A0
void vehWheel::FUN_0056d4a0(float *slip, float velocity, float speed)
{
	speed = fabsf(speed);
	if (velocity == 0.0f)
		*slip = 0.0f;
	else if (fabsf(velocity) < speed)
		*slip = velocity / speed;
	else
		*slip = Sign(velocity);
}

// Places the wheel and the probe. vehSim calls it before it tests the probes.
// 0x0056D870
void vehWheel::FUN_0056d870()
{
	const Matrix34 &matrix = CarSim ? CarSim->GetMatrix() : InertialCS->Matrix;

	if (SteeringLimit != 0.0f) {
		WheelMatrix.MakeRotateY(SteeringAngle);
		WheelMatrix.d = Center;
		WheelMatrix.d.x -= InnerOffset;
		WheelMatrix.d.AddScaled(WheelMatrix.a, InnerOffset);
	} else {
		WheelMatrix.Identity3x3();
		WheelMatrix.d = Center;
	}
	WheelMatrix.d.y += HeightOffset;
	WheelMatrix.Dot(matrix);

	Vector3 start, end;
	start.AddScaled(WheelMatrix.d, matrix.b, SuspensionLimit + 0.5f);
	end.AddScaled(WheelMatrix.d, matrix.b, -(Radius * 1.414f + SuspensionExtent));
	if (ProbeInnerSide) {
		Vector3 offset;
		offset.Scale(WheelMatrix.a, InnerOffset);
		start.Add(offset);
		end.Add(offset);
	}
	Probe.Set(start, end);
}

// 0x0056DA50
float vehWheel::GetBumpDisplacement(float distance)
{
	if (!Material || Material->Height == 0.0f)
		return 0.0f;
	BumpDistance += (irand() * (1.0f / 32768.0f) + 0.618f) * datTimeManager::GetSeconds() * distance;
	BumpDistance = fmodf(BumpDistance, Material->Width);
	return sinf(BumpDistance / Material->Width * (2.0f * PI)) * Material->Height;
}

// Moves the tire over the ground. At the limit it slides back, and slide becomes 0.
// 0x0056DB00
void vehWheel::FUN_0056db00(float *disp, float limit, float move, float relax, float *slide, bool *sticking)
{
	float newDisp;
	if (move >= 0.0f) {
		newDisp = *disp + move;
		if (limit >= newDisp) {
			*disp = newDisp;
			*slide = move;
			*sticking = true;
		} else {
			newDisp = *disp - relax;
			if (limit > newDisp)
				newDisp = limit;
			*disp = newDisp;
			*slide = 0.0f;
			*sticking = false;
		}
	} else {
		newDisp = *disp + move;
		if (limit <= newDisp) {
			*disp = newDisp;
			*slide = move;
			*sticking = true;
		} else {
			newDisp = relax + *disp;
			if (limit < newDisp)
				newDisp = limit;
			*disp = newDisp;
			*slide = 0.0f;
			*sticking = false;
		}
	}
}

// 0x0056E6A0
void vehWheel::SetInputs(float steering, float brakes, float handbrake)
{
	SteeringAngle = -(steering * SteeringLimit);
	SteeringAngle = (1.0f - SteeringAngle * SteeringOffset * Sign(Center.x)) * SteeringAngle;
	BrakeTorque = brakes * MaxBrakeTorque + handbrake * MaxHandbrakeTorque;
}

// Brakes with a part of the largest friction, whatever BrakeCoef is.
// 0x0056E720
void vehWheel::FUN_0056e720(float scale)
{
	BrakeTorque = StaticFric * NormalLoad * Radius * scale;
}

// 0x0056D0F0
float vehWheel::GetVisualDispVert()
{
	return Clamp((Radius * 0.05f) / NormalLoad * SuspensionForce, 0.0f, Radius * 0.2f);
}

// 0x0056E740
void vehWheel::CopyVars(const vehWheel *wheel)
{
	SuspensionDampCoef = wheel->SuspensionDampCoef;
	SuspensionLimit = wheel->SuspensionLimit;
	SuspensionExtent = wheel->SuspensionExtent;
	SuspensionClamp = wheel->SuspensionClamp;
	SuspensionFactor = wheel->SuspensionFactor;
	SteeringLimit = wheel->SteeringLimit;
	CamberLimit = wheel->CamberLimit;
	WobbleLimit = wheel->WobbleLimit;
	AxleLimit = wheel->AxleLimit;
	SteeringOffset = wheel->SteeringOffset;
	BrakeCoef = wheel->BrakeCoef;
	HandbrakeCoef = wheel->HandbrakeCoef;
	Radius = wheel->Radius;
	Width = wheel->Width;
	TireDispLimitLong = wheel->TireDispLimitLong;
	TireDampCoefLong = wheel->TireDampCoefLong;
	TireDragCoefLong = wheel->TireDragCoefLong;
	TireDispLimitLat = wheel->TireDispLimitLat;
	TireDampCoefLat = wheel->TireDampCoefLat;
	TireDragCoefLat = wheel->TireDragCoefLat;
	OptimumSlipPercent = wheel->OptimumSlipPercent;
	StaticFric = wheel->StaticFric;
	SlidingFric = wheel->SlidingFric;
}

// 0x0056E800
void vehWheel::FileIO(datParser &parser)
{
	parser.AddValue("SuspensionExtent", &SuspensionExtent);
	parser.AddValue("SuspensionLimit", &SuspensionLimit);
	parser.AddValue("SuspensionFactor", &SuspensionFactor);
	parser.AddValue("SuspensionDampCoef", &SuspensionDampCoef);
	parser.AddValue("SuspensionClamp", &SuspensionClamp);
	parser.AddValue("SteeringLimit", &SteeringLimit);
	parser.AddValue("SteeringOffset", &SteeringOffset);
	parser.AddValue("BrakeCoef", &BrakeCoef);
	parser.AddValue("HandbrakeCoef", &HandbrakeCoef);
	parser.AddValue("CamberLimit", &CamberLimit);
	parser.AddValue("WobbleLimit", &WobbleLimit);
	parser.AddValue("AxleLimit", &AxleLimit);
	parser.AddValue("TireDispLimitLong", &TireDispLimitLong);
	parser.AddValue("TireDampCoefLong", &TireDampCoefLong);
	parser.AddValue("TireDragCoefLong", &TireDragCoefLong);
	parser.AddValue("TireDispLimitLat", &TireDispLimitLat);
	parser.AddValue("TireDampCoefLat", &TireDampCoefLat);
	parser.AddValue("TireDragCoefLat", &TireDragCoefLat);
	parser.AddValue("OptimumSlipPercent", &OptimumSlipPercent);
	parser.AddValue("StaticFric", &StaticFric);
	parser.AddValue("SlidingFric", &SlidingFric);
}
