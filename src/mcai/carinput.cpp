// The file name and the names are ours.
#include "mcai/carinput.h"
#include <math.h>
#include "data/timemgr.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/cardriver.h"
#include "mcgame/carpickups.h"
#include "mcgame/input.h"
#include "ph/impact.h"
#include "vector/mathutil.h"
#include "vehicle/aero.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"

static float HitRate = 2.0f;                             // 0x00662974
static float HitEndRate = 1.0f;
static float HitAeroScale = 0.7f;
static float TurnRadius = 3.0f;
static float TurnRadiusPerSpeed = 0.1f;
static float ReverseRadiusScale = 1.1f;
static float SpeedUpScale = 2.0f;
static float SlowDownScale = 20.0f;
static float MaxSteering = 1.0f;
static float Unknown662998 = 0.95f;
static float SteeringBackRate = 4.0f;
static float SteeringRate = 6.0f;
static float BrakesOnRate = 2.0f;
static float BrakesOffRate = 30.0f;
static float HandbrakeRate = 10.0f;
static float ThrottleRate = 35.0f;

// 0x004BBA10
void aiCarInput::Reset()
{
	Goal.Clear();
	Throttle = 0.0f;
	Brakes = 0.0f;
	ThrottleLimit = 1.0f;
	Handbrake = 1.0f;
	TurnRadiusScale = 1.0f;
	Steering = 0.0f;
	Gear = 1;
	GearTime = 0.0f;
	ReverseTime = 1.666f;
	HitAmount = 0.0f;
	for (int i = 0; i < NumPoints; i++)
		Points[i].Set(0.0f, 0.0f, 0.0f);
	UseSST = false;
	UseNitro = false;
	UsePowerup = 0;
	Burnout = false;
	Unknown115 = false;
	HandbrakeAllowed = true;
}

// A hit from the side throws the car off its way, and the rider off a bike. What the flag 0x800 stands for is not known.
// 0x004BBAA0
void aiCarInput::Impact(const phImpact *impact, const phInst *other)
{
	if (other && CarSim->Speed > 25.0f && other->Archetype && (other->Archetype->TypeFlags & 0x800)) {
		Vector3 offset;
		offset.Subtract(other->Matrix.d, CarSim->GetICS()->Matrix.d);
		float behind = offset.FlatDot(CarSim->GetICS()->Matrix.c);
		float side = fabsf(impact->GetTotalImpulse(other).FlatDot(CarSim->Collider->InertialCS->GetMatrix().a));
		if ((Car->GetSim()->IsBike() || behind > 1.0f) && side > 100.0f) {
			float rate = (Clamp((CarSim->Speed - 90.0f * MPH) * (1.0f / (90.0f * MPH)), 0.0f, 1.0f) + 1.0f) * HitRate;
			if (Car->GetSim()->IsBike())
				rate *= 5.0f;
			Approach(HitAmount, 1.0f, rate, datTimeManager::GetSeconds());
			if (Car->GetSim()->IsBike() && HitAmount > 0.5f) {
				Vector3 push = impact->GetTotalImpulse(other);
				if (Car->Driver)
					Car->Driver->Virtual2C(&push);
				Car->GetSim()->SetMode(vehCarSim::MODE_WIPEOUT);
				Car->GetDamage()->Unknown60 = Car->GetDamage()->WipeoutDelay;
			}
		}
	}
}

// 0x004BBC40
void aiCarInput::SetRaceLine(int raceLine)
{
	RaceLine = raceLine;
}

// 0x004BBC50
void aiCarInput::SetGoal(const aiDriveGoal &goal)
{
	Goal.Copy(goal);
}

// 0x004BBC60
float GetSteering(const carAIInfo *info, bool scale, float speed, float angle, float maxSteering)
{
	float steering = fabsf(angle) * info->SteerScalar;
	if (steering < 0.0f)
		steering = 0.0f;
	else if (steering > maxSteering)
		steering = maxSteering;
	if (scale && speed > 13.4112f)
		steering = powf(steering, info->SteerGamma);
	return Sign(angle) * steering;
}

// Whether the place is outside of both of the smallest circles that the back of the car can drive.
// 0x004BC0C0
bool aiCarInput::CanReach(const Vector3 &position)
{
	const Matrix34 &matrix = CarSim->Collider->GetMatrix();
	float radius = (CarSim->GetSpeed() * TurnRadiusPerSpeed + TurnRadius) * TurnRadiusScale;
	float axle = CarSim->WheelBackLeft->Center.z;
	float radius2 = radius * radius;
	float side = sqrtf(radius2 - axle * axle);
	Vector3 offset(position);
	offset.Subtract(matrix.d);
	Vector3 back;
	back.Scale(matrix.c, axle);
	offset.Subtract(back);
	if (offset.x * matrix.c.x + offset.z * matrix.c.z < 0.0f) {
		Vector3 right(matrix.a);
		Vector3 left(matrix.a);
		right.Scale(side);
		left.Scale(-side);
		return offset.FlatDist2(right) > radius2 && offset.FlatDist2(left) > radius2;
	}
	float reach = radius + side;
	return offset.x * offset.x + offset.z * offset.z > reach * reach;
}

// 0x004BC220
aiCarInput::aiCarInput(mcCar *car) : vehInput(0)
{
	Car = car;
	CarSim = car->GetSim();
	Device = -1;
	Reset();
}

// 0x004BCAE0
void aiCarInput::Update()
{
	if (Burnout) {
		CarSim->Throttle = 1.0f;
		Steering = 0.0f;
		CarSim->Steering = 0.0f;
		CarSim->Handbrake = 1.0f;
		CarSim->Brakes = 0.0f;
		Gear = 2;
		CarSim->Transmission->SetCurrentGear(2);
		CarSim->Transmission->GearTime = 0.0f;
		return;
	}
	if (Unknown115) {
		CarSim->Throttle = 1.0f;
		CarSim->Steering = 0.0f;
		CarSim->Handbrake = 0.0f;
		CarSim->Brakes = 1.0f;
		Gear = 1;
		CarSim->Transmission->SetCurrentGear(1);
		CarSim->Transmission->GearTime = 0.0f;
		return;
	}
	int gear = Gear;
	UpdateDriving();
	if (Gear != gear)
		CarSim->SetGear(Gear - 1);
	if (CarSim->SSTurbo->Active)
		Throttle = Min(Throttle, 0.7f);
	CarSim->Throttle = Min(Throttle, ThrottleLimit);
	CarSim->Steering = Steering;
	CarSim->Handbrake = Handbrake;
	CarSim->Brakes = Brakes;
	if (UseSST && fabsf(Steering) <= 0.01f && Throttle >= 0.99f) {
		Flags |= mcInput::FLAG_TURBO;
		UseSST = false;
	}
	if ((Flags & mcInput::FLAG_TURBO) && CarSim->SSTurbo) {
		CarSim->SSTurbo->Activate();
		Flags &= ~mcInput::FLAG_TURBO;
	}
	if (UseNitro) {
		Flags |= mcInput::FLAG_NITRO;
		UseNitro = false;
	}
	if ((Flags & mcInput::FLAG_NITRO) && CarSim->Nitro) {
		CarSim->Nitro->Activate();
		Flags &= ~mcInput::FLAG_NITRO;
	}
	if (UsePowerup) {
		Flags |= mcInput::FLAG_POWERUP;
		if (UsePowerup < 0)
			Flags |= mcInput::FLAG_POWERUP_BACKWARDS;
		UsePowerup = 0;
	}
	if ((Flags & mcInput::FLAG_POWERUP) && Car->Pickups) {
		Car->Pickups->UsePowerup((Flags & mcInput::FLAG_POWERUP_BACKWARDS) != 0);
		Flags &= ~mcInput::FLAG_POWERUP;
	}
	if (CarSim->AirTime > 0.01f && Goal.Unknown24) {
		Pitch = Clamp(CarSim->GetICS()->GetMatrix().c.y * 10.0f, -1.0f, 1.0f);
		Roll = Clamp(Steering * 2.0f, -1.0f, 1.0f);
		Flags |= mcInput::FLAG_WEIGHT_TRANSFER;
	} else if (Car->GetSim()->IsBike()) {
		Handbrake = 0.0f;
		float steering = fabsf(Steering);
		if (steering > 0.5f) {
			Roll = Clamp(Steering, -1.0f, 1.0f);
			Flags |= mcInput::FLAG_WEIGHT_TRANSFER;
		} else {
			Flags &= ~mcInput::FLAG_WEIGHT_TRANSFER;
			Roll = 0.0f;
			Pitch = 0.0f;
			if (Unknown116 && steering < 0.075f && Throttle >= 1.0f && CarSim->Speed > 10.0f && CarSim->Speed < 50.0f) {
				Pitch = -Clamp((-45.0f * 0.01745f - asinf(CarSim->GetMatrix().c.y)) * 2.0f, -1.0f, 1.0f);
				Flags |= mcInput::FLAG_WEIGHT_TRANSFER;
			// A mistake of the original: the bracket stands in the wrong place.
			} else if (Unknown117 && fabsf(Steering < 0.075f) && Throttle >= 1.0f && CarSim->Speed > 50.0f) {
				Pitch = -1.0f;
				Flags |= mcInput::FLAG_WEIGHT_TRANSFER;
			}
		}
		if (CarSim->Speed > 25.0f) {
			float limit = 1.0f - steering;
			Brakes = Clamp(Brakes, 0.0f, limit * limit);
			Throttle = Clamp(Throttle, 0.0f, limit);
		}
	} else {
		Pitch = 1.0f;
	}
	Approach(HitAmount, 0.0f, HitEndRate, datTimeManager::GetSeconds());
}
