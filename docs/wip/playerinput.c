// Not exact: functions of src/age/vehicle/playerinput.c.
#include "vehicle/playerinput.h"
#include "vehicle/engine.h"
#include "vehicle/sim.h"
#include "vehicle/transmission.h"
#include "data/replay.h"
#include "data/timemgr.h"
#include "input/deadzone.h"
#include "input/keyboard.h"
#include "input/mouse.h"
#include "input/pad.h"
#include "vector/mathutil.h"
#include <math.h>

float vehPlayerInput::SteeringRate = 24.0f;

// Moves the steering a part of the way to where the player has it. Our name.
inline float vehPlayerInput::SmoothSteering(float steering, float goal)
{
	float part = Min(datTimeManager::GetSeconds() * SteeringRate, 1.0f);
	steering += (goal - steering) * part;
	return steering;
}

// 0x00568020: 12 lines, only registers around the calls of Upshift and Downshift and the last CurrentGear.
// 0x00568020
void vehPlayerInput::UpdateMouse()
{
	Throttle = ioMouse::GetButtons() & 1 ? 1.0f : 0.0f;
	if (Throttle > 0.0f && CarSim->Throttle <= 0.0f) {
		if (ThrottleTime < 0.2f)
			CarSim->Engine->StartBoost(0.0f);
		ThrottleTime = 0.0f;
	} else
		ThrottleTime += datTimeManager::GetSeconds();
	CarSim->Throttle = Throttle;
	CarSim->Brakes = Brakes = ioMouse::GetButtons() & 2 ? 1.0f : 0.0f;

	float steering = AddDeadZone(Clamp(ioMouse::GetX(), 0.0f, 1.0f) * 2.0f - 1.0f);
	Steering = steering * fabsf(steering);
	CarSim->Steering = SmoothSteering(CarSim->Steering, Steering);
	CarSim->Handbrake = Handbrake = ioKeyboard::KeyDown(KEY_SPACE) ? 1.0f : 0.0f;

	if (ioKeyboard::KeyPressed(KEY_R)) {
		if (CarSim->Transmission->CurrentGear)
			CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_REVERSE);
		else
			CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
	}
	if (ioKeyboard::KeyPressed(KEY_D))
		CarSim->Transmission->Mode = 1 - CarSim->Transmission->Mode;
	if (ioKeyboard::KeyPressed(KEY_A))
		Gear = CarSim->Transmission->Upshift();
	else if (ioKeyboard::KeyPressed(KEY_Z))
		Gear = CarSim->Transmission->Downshift();
	Gear = CarSim->Transmission->CurrentGear;

	Pitch = (ioKeyboard::KeyDown(KEY_S) ? -1.0f : 0.0f) + (ioKeyboard::KeyDown(KEY_X) ? 1.0f : 0.0f);
}

// 0x00568620: the same instructions, some stores of the results are one or two places earlier in ours.
// Rounds a value from 0 to 1 to what a byte of a recording can hold, and gives the byte too. Our name. The input class of the game has
// the same two functions, and LINK merged them.
// 0x0046AB20
static float RoundToByte(float value, unsigned char *byte)
{
	*byte = (unsigned char)(value * 255.0f);
	return *byte * (1.0f / 255.0f);
}

// The same for a value from -1 to 1.
// 0x0046AB50
static float RoundToSignedByte(float value, signed char *byte)
{
	*byte = (signed char)(value * 127.0f);
	return *byte * (1.0f / 127.0f);
}

// 0x00568620
void vehPlayerInput::Record()
{
	unsigned char throttle, brakes, handbrake, gear, flags;
	signed char steering, pitch, roll;

	Throttle = RoundToByte(Throttle, &throttle);
	Brakes = RoundToByte(Brakes, &brakes);
	Handbrake = RoundToByte(Handbrake, &handbrake);
	Steering = RoundToSignedByte(Steering, &steering);
	gear = (unsigned char)Gear;
	Gear = gear;
	flags = (unsigned char)Flags;
	Flags = flags;
	Pitch = RoundToSignedByte(Pitch, &pitch);
	Roll = RoundToSignedByte(Roll, &roll);

	CarSim->Throttle = Throttle;
	CarSim->Brakes = Brakes;
	CarSim->Handbrake = Handbrake;
	CarSim->Steering = Steering;
	CarSim->Transmission->SetCurrentGear(Gear);

	datReplay::RecordByte(throttle);
	datReplay::RecordByte(brakes);
	datReplay::RecordByte(handbrake);
	datReplay::RecordByte(steering);
	datReplay::RecordByte(gear);
	datReplay::RecordByte(flags);
	datReplay::RecordByte(pitch);
	datReplay::RecordByte(roll);
}

// 0x00568760: only registers around the calls of Upshift and Downshift and the last CurrentGear, and some more registers.
// 0x00568760
void vehPlayerInput::UpdateKeyboard()
{
	if (OnePedal) {
		float value;
		if (ioKeyboard::KeyDown(KEY_UP))
			value = 1.0f;
		else if (ioKeyboard::KeyDown(KEY_DOWN))
			value = -1.0f;
		else
			value = 0.0f;
		UpdatePedal(value);
	} else {
		CarSim->Throttle = Throttle = ioKeyboard::KeyDown(KEY_UP) ? 1.0f : 0.0f;
		CarSim->Brakes = Brakes = ioKeyboard::KeyDown(KEY_DOWN) ? 1.0f : 0.0f;
		if (ioKeyboard::KeyPressed(KEY_R)) {
			if (CarSim->Transmission->CurrentGear)
				Gear = CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_REVERSE);
			else
				Gear = CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
		}
	}

	if (ioKeyboard::KeyPressed(KEY_UP)) {
		if (ThrottleTime < 0.2f)
			CarSim->Engine->StartBoost(0.0f);
		ThrottleTime = 0.0f;
	} else
		ThrottleTime += datTimeManager::GetSeconds();

	float steering = (ioKeyboard::KeyDown(KEY_LEFT) ? -1.0f : 0.0f) + (ioKeyboard::KeyDown(KEY_RIGHT) ? 1.0f : 0.0f);
	Steering = steering * fabsf(steering);
	CarSim->Steering = SmoothSteering(CarSim->Steering, Steering);
	CarSim->Handbrake = Handbrake = ioKeyboard::KeyDown(KEY_SPACE) ? 1.0f : 0.0f;

	if (ioKeyboard::KeyPressed(KEY_D))
		CarSim->Transmission->Mode = 1 - CarSim->Transmission->Mode;
	if (ioKeyboard::KeyPressed(KEY_A))
		Gear = CarSim->Transmission->Upshift();
	else if (ioKeyboard::KeyPressed(KEY_Z))
		Gear = CarSim->Transmission->Downshift();
	Gear = CarSim->Transmission->CurrentGear;
}

// 0x005689E0: 16 lines, only registers around the calls of Upshift and Downshift and the last CurrentGear.
// 0x005689E0
void vehPlayerInput::UpdatePad()
{
	const ioPad &pad = ioPad::GetPad(Player);
	float value;
	if (PedalOnLeftStick)
		value = AddDeadZone(pad.GetLeftY(), 0.3f);
	else
		value = AddDeadZone(pad.GetRightY(), 0.3f);

	if (OnePedal) {
		if (pad.GetButtons() & ioPad::CROSS)
			value = 1.0f;
		else if (pad.GetButtons() & ioPad::SQUARE)
			value = -1.0f;
		UpdatePedal(-value);
	} else {
		if (pad.GetPressed() & ioPad::CROSS) {
			if (ThrottleTime < 0.2f)
				CarSim->Engine->StartBoost(0.0f);
			ThrottleTime = 0.0f;
		} else
			ThrottleTime += datTimeManager::GetSeconds();

		CarSim->Throttle = Throttle = pad.GetButtons() & ioPad::CROSS ? 1.0f : Clamp(-value, 0.0f, 1.0f);
		CarSim->Brakes = Brakes = pad.GetButtons() & ioPad::SQUARE ? 1.0f : Clamp(value, 0.0f, 1.0f);
		if (pad.GetPressed() & ioPad::TRIANGLE) {
			if (CarSim->Transmission->CurrentGear)
				Gear = CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_REVERSE);
			else
				Gear = CarSim->Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);
		}
	}

	CarSim->Handbrake = Handbrake = pad.GetButtons() & ioPad::CIRCLE ? 1.0f : 0.0f;
	float steering = AddDeadZone(pad.GetLeftX());
	Steering = steering * fabsf(steering);
	CarSim->Steering = SmoothSteering(CarSim->Steering, Steering);

	if (pad.GetPressed() & ioPad::L1)
		Gear = CarSim->Transmission->Downshift();
	else if (pad.GetPressed() & ioPad::L2)
		Gear = CarSim->Transmission->Upshift();
	Gear = CarSim->Transmission->CurrentGear;

	if (pad.GetButtons() & ioPad::R1) {
		float pitch = AddDeadZone(pad.GetLeftY());
		Pitch = pitch * fabsf(pitch);
		float roll = AddDeadZone(pad.GetLeftX());
		Roll = roll * fabsf(roll);
	} else {
		Pitch = 0.0f;
		Roll = 0.0f;
	}
}
