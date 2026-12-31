// Names: see carsim.h. #line gives an allocation its original line number, which the exe holds.
#include "mcgame/carsim.h"
#include "core/new.h"
#include "data/parser.h"
#include "mceffects/slipstream.h"
#include "mcgame/car.h"
#include "mcgame/caraudio.h"
#include "vector/mathutil.h"

#define MPS_TO_MPH 2.237f

// 0x004D3FF0
void carSSTurbo::Reset()
{
	Active = false;
	Charge = 0.0f;
	Charged = false;
	FullTime = 0.0f;
	FOV = 0.0f;
	Unknown64 = false;
	Effect->Reset();
}

// 0x004D4010
void carSSTurbo::Init(int player, mcCar *car, const char *name)
{
	Player = player;
	Car = car;
#line 110
	Effect = NEW mcSlipstreamEffect;
	Effect->Init(car->GetSim());
	Effect->LoadModels(name);
}

// How good the slipstream of another car is here. It gets wider with the distance.
// 0x004D4070
float carSSTurbo::GetDraft(mcCar *leader)
{
	Matrix34 matrix;
	matrix.Set(leader->Matrix);
	float speed = leader->GetSim()->GetSpeed() * MPS_TO_MPH;
	float minSpeed = leader->GetSim()->SSTurbo->MinSpeed;
	float maxSpeed = leader->GetSim()->SSTurbo->MaxSpeed;
	if (speed < minSpeed)
		return 0.0f;
	float strength;
	if (speed >= maxSpeed)
		strength = 1.0f;
	else
		strength = (speed - minSpeed) / maxSpeed;

	Vector3 position;
	position.Set(Car->Matrix.d);
	matrix.Inverse();
	matrix.Transform(position);
	float length = leader->GetSim()->SSTurbo->EnvelopeD1;
	float nearWidth = leader->GetSim()->SSTurbo->EnvelopeD2;
	float farWidth = leader->GetSim()->SSTurbo->EnvelopeD3;
	if (position.z < 0.0f || position.z > length || Abs(position.x) > farWidth)
		return 0.0f;
	float distance = position.z / length;
	float side = Abs(position.x / ((farWidth - nearWidth) * distance + nearWidth));
	return (1.0f - side) * (1.0f - distance) * strength;
}

// 0x004D4220
void carSSTurbo::Stop()
{
	Active = false;
	Charge = 0.0f;
	Charged = false;
	FullTime = 0.0f;
}

// 0x004D4230
void carSSTurbo::Start()
{
	Active = true;
	Charge = 1.0f;
	Unknown34 = 0.0f;
	if (Car->GetAudio()->Unknown068)
		Car->GetAudio()->Unknown06C = 1;
}

// 0x004D4260
bool carSSTurbo::CanActivate()
{
	vehCarSim *sim = Car->GetSim();
	if (!(sim->Locked & vehCarSim::LOCKED_BOOST) && sim->Mode == vehCarSim::MODE_DRIVE && Charged && Charge >= 1.0f && !Active)
		return true;
	return false;
}

// 0x004D42A0
void carSSTurbo::Activate()
{
	if (CanActivate())
		Start();
}

// 0x004D42B0
void carSSTurbo::FileIO(datParser &parser)
{
	parser.AddValue("turboBoostExp", &TurboBoostExp);
	parser.AddValue("turboBoostAmount", &TurboBoostAmount);
	parser.AddValue("turboUseTime", &TurboUseTime);
	parser.AddValue("turboRegenTime", &TurboRegenTime);
	parser.AddValue("turboFalloffTime", &TurboFalloffTime);
	parser.AddValue("chargedFalloffTime", &ChargedFalloffTime);
	parser.AddValue("fovOutTime", &FovOutTime);
	parser.AddValue("fovInTime", &FovInTime);
	parser.AddValue("turboFOV", &TurboFOV);
	parser.AddValue("blurOffTime", &BlurOffTime);
	parser.AddValue("blurStartAmount", &BlurStartAmount);
	parser.AddValue("stayFullTime", &StayFullTime);
	parser.AddValue("loseCHargeSpeed", &LoseChargeSpeed);
	parser.AddValue("envelopeD1", &EnvelopeD1);
	parser.AddValue("envelopeD2", &EnvelopeD2);
	parser.AddValue("envelopeD3", &EnvelopeD3);
	parser.AddValue("flameTime", &FlameTime);
	parser.AddValue("flameSize", &FlameSize);
	Effect->FileIO(parser);
}

// 0x004D4460
carSSTurbo::carSSTurbo()
{
	TurboBoostExp = 3.0f;
	TurboBoostAmount = 100.0f;
	TurboUseTime = 1.5f;
	TurboRegenTime = 0.75f;
	TurboFalloffTime = 15.0f;
	ChargedFalloffTime = 0.9f;
	Charge = 0.0f;
	Active = false;
	Charged = false;
	TurboFOV = 30.0f;
	NormalFOV = 0.0f;
	FovOutTime = 1.0f;
	FovInTime = 2.0f;
	Unknown34 = 10000.0f;
	FOV = 0.0f;
	BlurOffTime = 0.25f;
	BlurStartAmount = 0.25f;
	Blur = 1.0f;
	EnvelopeD1 = 38.0f;
	EnvelopeD2 = 1.0f;
	EnvelopeD3 = 3.625f;
	FlameTime = 1.5f;
	FlameSize = 1.0f;
	AlwaysCharge = false;
	StayFullTime = 1.0f;
	FullTime = 0.0f;
	Unknown64 = false;
	MinSpeed = 20.0f;
	MaxSpeed = 100.0f;
	LoseChargeSpeed = 20.0f;
	Draft = 0.0f;
	Follower = 0;
	Leader = 0;
	Effect = 0;
	ShowBlur = true;
}

// 0x004D4530
carSSTurbo::~carSSTurbo()
{
	delete Effect;
}
