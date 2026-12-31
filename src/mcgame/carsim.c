// Names: see carsim.h. #line gives an allocation its original line number, which the exe holds.
#include "mcgame/carsim.h"
#include "core/new.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/progressmanager.h"
#include "ph/archetype.h"
#include "ph/bound.h"
#include "vector/mathutil.h"
#include "vehicle/bound.h"
#include "vehicle/engine.h"
#include "vehicle/gyro.h"
#include "vehicle/stuck.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"

// 0x004D2310
vehCarSim::vehCarSim()
{
	SSSThreshold = 0.0f;
	SSSValue = 1.0f;
	HillHorsepowerFactor = 0.0f;
	Mode = MODE_DRIVE;
	CarFrictionHandlingWipeout = 1.5f;
	Unknown160 = 1.0f;
	AeroDampFactor = 0.25f;
	LandingDampFactor = 2.5f;
	Direction.Set(0.0f, 0.0f, 1.0f);
	AIInfo = 0;
	Nitro = 0;
	SSTurbo = 0;
	Damage = 0;
	Burnout = 0.0f;
	BurnoutState = 0;
	IsBurningOut = 0;
	InputFlags = 0;
	Locked = 0;
	CenterOfMassY = 0.0f;
	CenterOfMassZ = 0.0f;
	SteeringLimit = 0.0f;
	BurnoutThresholdSpeed = 20.0f;
	BurnoutIncreaseSpeed = 0.04f;
	BurnoutDecreaseSpeed = 0.02f;
	BurnoutBoostSpeed = 25.0f;
	BurnoutDamageAmount = 10.0f;
	MediumLod = 50.0f;
	LowLod = 75.0f;
	VeryLowLod = 100.0f;
}

// 0x004D2420
vehCarSim::~vehCarSim()
{
	delete AIInfo;
	delete Nitro;
	delete SSTurbo;
}

// 0x004D2470
void vehCarSim::MakeCollider(const char *name, phInst *inst)
{
	vehChassis::MakeCollider(name, inst);
	inst->SetFlags(4, true);
	inst->Archetype->SetTypeFlags(0x8000, true);
	inst->Archetype->SetTypeFlags(0x20000, true);
	inst->Archetype->SetIncludeFlags(0x4000, true);
}

// 0x004D24C0
void vehCarSim::MakeAero(const char *name)
{
#line 147
	Aero = NEW mcCarAero;
	Aero->Init(this);
}

// 0x004D2510
void vehCarSim::MakeFluid(const char *name)
{
#line 155
	Fluid = NEW mcCarSplash;
	Fluid->Init(this, GetBound()->Min, GetBound()->Max);
}

// 0x004D2560
void vehCarSim::MakeWheels(const char *name)
{
	vehChassis::MakeWheels(name);
	for (int i = 0; i < WheelCount; i++) {
		if (i < 2) {
			Wheels[i].BrakeCoef = 0.25f;
			if (WheelCount > 2)
				Wheels[i].SteeringOffset = 0.15f;
		} else
			Wheels[i].BrakeCoef = 1.1f;
		Wheels[i].TireDispLimitLong = 0.075f;
		Wheels[i].TireDampCoefLong = 0.4f;
		Wheels[i].TireDragCoefLong = 0.0f;
		Wheels[i].SuspensionLimit = 0.33f;
	}
}

// 0x004D25F0
void vehCarSim::AfterLoad()
{
	vehChassis::AfterLoad();
	if (CenterOfMassY == 0.0f)
		CenterOfMassY = CenterOfMass.y;
	CenterOfMassZ = CenterOfMass.z;
	if (SteeringLimit == 0.0f)
		SteeringLimit = Wheels[0].SteeringLimit;
}

// 0x004D2890
float vehCarSim::GetSSSFactor(float speed)
{
	float factor = 1.0f;
	if (SSSThreshold != 0.0f) {
		if (speed < SSSThreshold)
			factor = (SSSValue - 1.0f) * EaseOut(speed / SSSThreshold) + 1.0f;
		else
			factor = SSSValue;
	}
	return factor;
}

// 0x004D2900
void vehCarSim::SetMode(int mode)
{
	Mode = mode;
	switch (mode) {
	case MODE_DRIVE:
		Transmission->SetForward();
		Transmission->GearTime = 0.0f;
		break;
	case MODE_UNKNOWN2: {
		Direction.Set(GetICS()->Velocity);
		float speed = Direction.Mag();
		if (speed > 1.0f)
			Direction.InvScale(speed);
		else
			Direction.Negate(GetInst()->Matrix.c);
		break;
	}
	case MODE_NEUTRAL:
		Transmission->SetNeutral();
		break;
	case MODE_WIPEOUT: {
		Direction.Set(GetICS()->Velocity);
		float speed = Direction.Mag();
		if (speed > 1.0f)
			Direction.InvScale(speed);
		else
			Direction.Negate(GetICS()->Velocity);
		break;
	}
	}
}

// 0x004D2A80
void vehCarSim::SetGear(int direction)
{
	if (Mode == MODE_DRIVE) {
		if (direction < 0)
			Transmission->SetReverse();
		else if (direction > 0)
			Transmission->SetForward();
	}
}

// 0x004D2AB0
void vehCarSim::SetCenterOfMass(const Vector3 &center)
{
	CenterOfMass = center;
}

// 0x004D2AD0
void vehCarSim::Update()
{
	float up = GetInst()->Matrix.b.y;
	if (up < 0.0f)
		up = 0.0f;
	float friction = (BoundFriction - 1.0f) * up + 1.0f;
	((vehBound *)GetBound())->SetFriction(friction);
	float elasticity = (BoundElasticity - 0.25f) * up + 0.25f;
	((vehBound *)GetBound())->SetElasticity(elasticity);

	Vector3 center;
	center.Set(CenterOfMass);
	float rate = CenterOfMassY * 2.0f;
	Approach(center.y, CenterOfMassY, rate, datTimeManager::GetSeconds());
	SetCenterOfMass(center);

	vehStuck *stuck = Damage->Car->Stuck;
	if (!OnGround() && (!stuck || stuck->State == vehStuck::STATE_FREE))
		AirTime += datTimeManager::GetSeconds();
	else if (AirTime > 0.0f)
		AirTime = -1.0f;
	else
		AirTime = 0.0f;
	if (AirTime == -1.0f)
		Transmission->GearTime = 0.0f;

	vehGyro *gyro = Damage->Car->Gyro;
	if (!Fluid->IsActive() && !gyro->RollSign && !gyro->PitchSign && (AirTime > 0.25f || GetInst()->Matrix.b.y < 0.0f))
		Aero->Scale = AeroDampFactor;
	else if (Aero->Scale != 1.0f)
		Approach(Aero->Scale, 1.0f, 2.0f, datTimeManager::GetSeconds());

	vehChassis::Update();
	if (Nitro)
		Nitro->Update();
	if (SSTurbo)
		SSTurbo->Update();
}

// 0x004D2CC0
void vehCarSim::ResetDamage()
{
	Damage->Reset();
}

// 0x004D2CD0
void vehCarSim::SetGroundEffect(float effect)
{
	for (int i = 0; i < WheelCount; i++)
		Wheels[i].GroundEffect = effect;
}

// 0x004D2D00
void vehCarSim::UpdateSlipstreamLock()
{
	mcUnlocking &progress = PROGRESSMGR->Progress;
	if (progress.IsSlipstreamUnlocked(false))
		Locked &= ~LOCKED_SLIPSTREAM;
	else
		Locked |= LOCKED_SLIPSTREAM;
}

// 0x004D2D40
void vehCarSim::FileIO(datParser &parser)
{
	vehChassis::FileIO(parser);
	parser.AddValue("SteeringLimit", &SteeringLimit);
	parser.AddValue("CenterOfMassY", &CenterOfMassY);
	parser.AddValue("SSSValue", &SSSValue);
	parser.AddValue("SSSThreshold", &SSSThreshold);
	parser.AddValue("HillHorsepowerFactor", &HillHorsepowerFactor);
	parser.AddValue("CarFrictionHandlingWipeout", &CarFrictionHandlingWipeout);
	parser.AddValue("AeroDampFactor", &AeroDampFactor);
	parser.AddValue("LandingDampFactor", &LandingDampFactor);
	if (Nitro)
		Nitro->FileIO(*parser.AddParser("Nitro"));
	if (SSTurbo)
		SSTurbo->FileIO(*parser.AddParser("SSTurbo"));
	if (AIInfo)
		AIInfo->FileIO(*parser.AddParser("AIInfo"));

	datParser *burnout = parser.AddParser("BurnOut");
	burnout->AddValue("Burnout_Threshold_Speed", &BurnoutThresholdSpeed);
	burnout->AddValue("Burnout_Increase_Speed", &BurnoutIncreaseSpeed);
	burnout->AddValue("Burnout_Decrease_Speed", &BurnoutDecreaseSpeed);
	burnout->AddValue("Burnout_Boost_Speed", &BurnoutBoostSpeed);
	burnout->AddValue("Burnout_Damage_Amount", &BurnoutDamageAmount);
	parser.AddValue("Medium_Lod", &MediumLod);
	parser.AddValue("Low_Lod", &LowLod);
	parser.AddValue("Very_Low_Lod", &VeryLowLod);
}

// 0x004D2F90
void vehCarSim::Reset()
{
	vehChassis::Reset();
	if (Nitro)
		Nitro->Reset();
	if (SSTurbo)
		SSTurbo->Reset();
	WheelSpeed = 0.0f;
	StandstillBrake = 0.0f;
	Mode = MODE_DRIVE;
	Direction.Set(0.0f, 0.0f, 1.0f);
	Burnout = 0.0f;
	BurnoutState = 0;
	IsBurningOut = 0;
	InputFlags = 0;

	Vector3 center;
	center.x = 0.0f;
	center.y = CenterOfMassY;
	center.z = CenterOfMassZ;
	SetCenterOfMass(center);
	for (int i = 0; i < WheelCount; i++)
		Wheels[i].ComputeConstants();
	WheelFrontLeft->SteeringLimit = SteeringLimit;
	if (WheelFrontRight)
		WheelFrontRight->SteeringLimit = SteeringLimit;
	AirTime = 0.0f;
	Aero->Scale = 1.0f;
	ProbeFlags |= 1;
}

// 0x004D3F50
void vehCarSim::UpdateLocks()
{
	mcUnlocking &progress = PROGRESSMGR->Progress;
	UpdateSlipstreamLock();
	if (progress.IsBurnoutUnlocked(false))
		Locked &= ~LOCKED_BURNOUT;
	else
		Locked |= LOCKED_BURNOUT;
	if (progress.IsTwoWheelUnlocked(false))
		Locked &= ~LOCKED_UNKNOWN2;
	else
		Locked |= LOCKED_UNKNOWN2;
	if (progress.IsGyroUnlocked(false))
		Locked &= ~LOCKED_GYRO;
	else
		Locked |= LOCKED_GYRO;
	if (progress.IsBoostUnlocked())
		Locked &= ~LOCKED_BOOST;
	else
		Locked |= LOCKED_BOOST;
}
