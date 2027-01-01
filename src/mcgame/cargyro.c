// Names: see cargyro.h.
#include "mcgame/cargyro.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "mcfe/cheatcodes.h"
#include "mcgame/carsim.h"
#include "vehicle/input.h"

// 0x004DC040
mcCarGyro::mcCarGyro()
{
	Input = 0;
	Spin180 = 10.0f;
	Reverse180 = 25.0f;
	LeanTorque = 75.0f;
	Yaw = 1.0f;
	Pitch = 1.5f;
	Roll = 30.0f;
	RollLimit = 0.1f;
	RollDamp = 0.15f;
	LeanLimit = 0.25f;
	LeanDamp = 0.15f;
	LeanImpulseUp = 50.0f;
	LeanImpulseDown = 100.0f;
	LeanSpeedMin = 10.0f;
	BurnoutTurn = 18.0f;
	TwoWheelSteerLimit = 0.1f;
	TwoWheelLeanAngle = 0.7f;
	TwoWheelCOG = 0.75f;
	WheelieTorque = 0.0f;
	DriftThrust = 0.0f;
	DriftDecay = 0.0f;
	DriftThrottle = 0.0f;
	TurnFactor = 0.0f;
	TwoWheelDrag = 0.0f;
}

// 0x004DC100
mcCarGyro::~mcCarGyro()
{
}

// 0x004DC110
void mcCarGyro::Init(vehCarSim *carSim, const char *name)
{
	carSim->HillHorsepowerFactor = 0.0f;
	vehGyro::Init(carSim, name);
	if (LeanImpulseUp == 0.0f)
		LeanImpulseUp = LeanTorque;
	if (LeanImpulseDown == 0.0f)
		LeanImpulseDown = LeanTorque * 2.0f;
	if (Cheats & CHEAT_GYRO)
		Yaw = Pitch = 6.75f;
}

// 0x004DC180
void mcCarGyro::AfterLoad()
{
	vehGyro::AfterLoad();
}

// 0x004DC190
void mcCarGyro::Reset()
{
	AirTime = 0.0f;
	LeanDelay = 0;
	PitchSign = 0;
	RollSign = 0;
	DriftThrottle = DriftDecay == 0.0f ? DriftThrust : 0.0f;
}

// 0x004DD3E0
void mcCarGyro::FileIO(datParser &parser)
{
	parser.AddValue("TurnFactor", &TurnFactor);
	parser.AddValue("Turn", &Turn);
	parser.AddValue("Drift", &Drift);
	parser.AddValue("Spin180", &Spin180);
	parser.AddValue("Reverse180", &Reverse180);
	parser.AddValue("Lean", &LeanTorque);
	parser.AddValue("Wheelie", &WheelieTorque);
	parser.AddValue("Yaw", &Yaw);
	parser.AddValue("Pitch", &Pitch);
	parser.AddValue("RollTorque", &Roll);
	parser.AddValue("RollLimit", &RollLimit);
	parser.AddValue("RollDamp", &RollDamp);
	parser.AddValue("DriftThrust", &DriftThrust);
	parser.AddValue("DriftDecay", &DriftDecay);
	parser.AddValue("BurnoutTurn", &BurnoutTurn);
	parser.AddValue("LeanLimit", &LeanLimit);
	parser.AddValue("LeanDamp", &LeanDamp);
	parser.AddValue("LeanImpulseUp", &LeanImpulseUp);
	parser.AddValue("LeanImpulseDn", &LeanImpulseDown);
	parser.AddValue("LeanSpeedMin", &LeanSpeedMin);
	parser.AddValue("TwoWheelSteerLimit", &TwoWheelSteerLimit);
	parser.AddValue("TwoWheelLeanAngle", &TwoWheelLeanAngle);
	parser.AddValue("TwoWheelCOG", &TwoWheelCOG);
	parser.AddValue("TwoWheelDrag", &TwoWheelDrag);
	parser.AddValue("TwoWheelPower", &((vehCarSim *)CarSim)->HillHorsepowerFactor);
}

// 0x004DD650
mcBikeGyro::mcBikeGyro()
{
	Input = 0;
	LeanAngle = 0.5f;
	Yaw = 1.0f;
	Pitch = 4.0f;
	Roll = 1.0f;
	LeanTorque = 0.0f;
	WheelieTorque = 0.0f;
	WheelieAngle = 0.6f;
	WheelieBoostAcceleration = 15.0f;
	WheelieBoostDuration = 2.0f;
	BrakeWobbleFrequency = 0.5f;
	BrakeWobbleAmplitude = 0.15f;
	BurnoutTurn = 50.0f;
	BurnoutLean = 50.0f;
	ReverseAcceleration = 5.0f;
	ReverseLimit = 0.5f;
	DriftThrust = 0.0f;
	DriftDecay = 0.0f;
	LeanFactor = 0.2f;
	TurnFactor = 0.8f;
	LeanOffsetCG = 0.15f;
	LeanBikeLimit = 0.87f;
	LeanGasLimit = 0.71f;
	LeanBrakeLimit = 0.5f;
	LeanSkidLimit = 0.34f;
}

// 0x004DD710
mcBikeGyro::~mcBikeGyro()
{
}

// 0x004DD720
void mcBikeGyro::Init(vehCarSim *carSim, const char *name)
{
	vehGyro::Init(carSim, name);
}

// 0x004DD730
void mcBikeGyro::Reset()
{
	PitchSign = 0;
	RollSign = 0;
	DriftThrottle = DriftDecay == 0.0f ? DriftThrust : 0.0f;
	BoostTime = 0.0f;
	WobbleTime = -1.0f;
	Vector3 center;
	center = CarSim->CenterOfMass;
	center.x = 0.0f;
	((vehCarSim *)CarSim)->SetCenterOfMass(center);
}

// 0x004DECB0
void mcBikeGyro::FileIO(datParser &parser)
{
	parser.AddValue("Turn", &Turn);
	parser.AddValue("Drift", &Drift);
	parser.AddValue("Spin180", &Spin180);
	parser.AddValue("Reverse180", &Reverse180);
	parser.AddValue("Yaw", &Yaw);
	parser.AddValue("Pitch", &Pitch);
	parser.AddValue("Roll", &Roll);
	parser.AddValue("Lean", &LeanTorque);
	parser.AddValue("LeanAngle", &LeanAngle);
	parser.AddValue("Wheelie", &WheelieTorque);
	parser.AddValue("WheelieAngle", &WheelieAngle);
	parser.AddValue("WheelieBoostAcc", &WheelieBoostAcceleration);
	parser.AddValue("WheelieBoostDuration", &WheelieBoostDuration);
	parser.AddValue("BrakeWobbleAmplitude", &BrakeWobbleAmplitude);
	parser.AddValue("BrakeWobbleFrequency", &BrakeWobbleFrequency);
	parser.AddValue("BurnoutTurn", &BurnoutTurn);
	parser.AddValue("BurnoutLean", &BurnoutLean);
	parser.AddValue("ReverseAcc", &ReverseAcceleration);
	parser.AddValue("ReverseLimit", &ReverseLimit);
	parser.AddValue("DriftThrust", &DriftThrust);
	parser.AddValue("DriftDecay", &DriftDecay);
	parser.AddValue("LeanFactor", &LeanFactor);
	parser.AddValue("TurnFactor", &TurnFactor);
	parser.AddValue("LeanOffsetCG", &LeanOffsetCG);
	parser.AddValue("LeanBikeLimit", &LeanBikeLimit);
	parser.AddValue("LeanGasLimit", &LeanGasLimit);
	parser.AddValue("LeanBrakeLimit", &LeanBrakeLimit);
	parser.AddValue("LeanSkidLimit", &LeanSkidLimit);
}
