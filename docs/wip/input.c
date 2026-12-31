// Belongs at the end of src/mcgame/input.c.
// UpdateKeyboard: everything is exact but one line of the wheel's code. In "(Steering + sqrtf(Steering)) * 0.5f" the retail code loads
// Steering twice (fld, fld, fsqrt, faddp); ours loads it once and adds it from memory. About 40 forms of that line were tried.
#include "mcgame/input.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/replay.h"
#include "data/timemgr.h"
#include "input/forcefeedback.h"
#include "input/joystick.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/car.h"
#include "mcgame/caraudio.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/control.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/hudMap.h"
#include "ph/material.h"
#include "vector/mathutil.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"

// How far to steer to start a drift.
static const float DRIFT_STEERING = 0.75f;

// i % count for a negative i too.
template <class T>
inline T Wrap(const T &i, const T &count)
{
	return i % count + (i < 0 ? count : 0);
}

// 0x0046B360
void mcInput::UpdateKeyboard()
{
	if (CurrentRace.GetPlayer() == Player) {
		Control->Update();

		float pedals = 0.0f;
		if (!GAMESTATE->PausedLocally) {
			if (Control->IsGasOnBrakeAxis()) {
				pedals = -Control->GetValue(ACTION_ANALOG_BRAKE);
			} else {
				pedals = -Control->GetValue(ACTION_ANALOG_GAS_BRAKE);
				pedals -= Control->GetValue(ACTION_ANALOG_GAS);
				pedals += Control->GetValue(ACTION_ANALOG_BRAKE);
			}
			pedals -= Control->GetValue(ACTION_BRAKE);
			pedals += Control->GetValue(ACTION_GAS);
			if (pedals < -1.0f)
				pedals = -1.0f;
			else if (pedals > 1.0f)
				pedals = 1.0f;
		}
		Brakes = 0.0f;
		Throttle = 0.0f;
		Direction = 0;
		UpdatePedals(pedals, &Throttle, &Brakes, &Direction);

		int automatic = CarSim->Transmission->Mode == vehTransmission::MODE_AUTOMATIC;
		Gear = CarSim->Transmission->CurrentGear;

		float handbrake = !GAMESTATE->PausedLocally && Control->GetValue(ACTION_HANDBRAKE) != 0.0f ? 1.0f : 0.0f;
		if (HandbrakeRate > 0.0f && handbrake > Handbrake)
			Approach(Handbrake, handbrake, HandbrakeRate, datTimeManager::GetSeconds());
		else
			Handbrake = handbrake;
		if (Direction < 0 && Handbrake > 0.0f)
			Throttle = 0.0f;

		bool wheel = false;
		if (SelectedStick > -1)
			wheel = ioJoystick::GetStick(SelectedStick).IsWheel();

		float steering = Steering;
		Steering = 0.0f;
		Steering = Control->GetValue(ACTION_ANALOG_STEER);
		Steering -= Control->GetValue(ACTION_STEER_LEFT);
		Steering += Control->GetValue(ACTION_STEER_RIGHT);
		if (Steering > 1.0f)
			Steering = 1.0f;
		if (Steering < -1.0f)
			Steering = -1.0f;
		if (wheel) {
			bool left = Steering < 0.0f;
			if (left)
				Steering *= -1.0f;
			Steering = (Steering + sqrtf(Steering)) * 0.5f;
			if (left)
				Steering *= -1.0f;
		}

		int drift = 0;
		if (SelectedStick != -1 && ioJoystick::GetStick(SelectedStick).HasDevice() && !wheel) {
			float factor = GetSSSFactor(CarSim->GetSpeed());
			float driftRate = DriftRate;
			if (driftRate > 0.0f && Steering > 0.95f && factor * 0.9f < steering)
				Approach(steering, Steering, driftRate, datTimeManager::GetSeconds());
			else if (driftRate > 0.0f && Steering < -0.95f && factor * -0.9f > steering)
				Approach(steering, Steering, driftRate, datTimeManager::GetSeconds());
			else if (SteerRate > 0.0f)
				Approach(steering, factor * Steering, SteerRate, datTimeManager::GetSeconds());
			else
				steering = factor * Steering;
			if (Control->GetValue(ACTION_WEIGHT_XFER) != 0.0f) {
				if (Steering > DRIFT_STEERING && LastSteering <= DRIFT_STEERING)
					drift = 1;
				else if (Steering < -DRIFT_STEERING && LastSteering >= -DRIFT_STEERING)
					drift = 1;
			}
			Steering = Clamp(steering, -1.0f, 1.0f);
		} else {
			if (Control->GetValue(ACTION_WEIGHT_XFER) != 0.0f) {
				if (Steering > DRIFT_STEERING && LastSteering <= DRIFT_STEERING)
					drift = 1;
				else if (Steering < -DRIFT_STEERING && LastSteering >= -DRIFT_STEERING)
					drift = 1;
			}
		}
		LastSteering = Steering;
		SetFlag(FLAG_DRIFT, drift != 0);
		SetFlag(FLAG_WEIGHT_TRANSFER, Control->GetValue(ACTION_WEIGHT_XFER) != 0.0f);
		UpdateLookBack(0, Unknown44);

		if (!GAMESTATE->PausedLocally && Control->GetValue(ACTION_HEADLIGHTS) != 0.0f) {
			if (Car->Pickups && Car->Pickups->CanUsePowerup()) {
				Flags &= ~FLAG_HEADLIGHTS;
				Flags |= FLAG_POWERUP;
			} else {
				Flags &= ~FLAG_POWERUP;
				Flags |= FLAG_HEADLIGHTS;
			}
		} else {
			Flags &= ~(FLAG_HEADLIGHTS | FLAG_POWERUP);
		}
		SetFlag(FLAG_POWERUP_BACKWARDS, !GAMESTATE->PausedLocally && Control->GetValue(ACTION_LOOKBACK) != 0.0f);

		if (!GAMESTATE->PausedLocally && Control->GetValue(ACTION_NITRO) != 0.0f) {
			carNitro *nitro = Car->GetSim()->Nitro;
			carSSTurbo *turbo = Car->GetSim()->SSTurbo;
			if (turbo->CanActivate() == true) {
				Flags &= ~FLAG_NITRO;
				Flags |= FLAG_TURBO;
			} else if (nitro && nitro->HasCharge() && !turbo->Active) {
				Flags &= ~FLAG_TURBO;
				Flags |= FLAG_NITRO;
			}
		} else {
			Flags &= ~(FLAG_TURBO | FLAG_NITRO);
		}
		SetFlag(FLAG_HORN, !GAMESTATE->PausedLocally && Control->GetValue(ACTION_HORN) != 0.0f);

		if (!GAMESTATE->PausedLocally && Control->IsPressed(ACTION_MAP) && RACESTATE->State < 6) {
			hudMapGlobal *map = GetPlayer(Player)->GetHud()->GetGlobalMap();
			if (map->IsVisible())
				map->SetVisible(false);
			else
				map->SetVisible(true);
		}
		if (!GAMESTATE->PausedLocally && Control->IsPressed(ACTION_MAP_ZOOM_IN))
			Unknown40 = Wrap(Unknown40 + 1, 4);
		if (!GAMESTATE->PausedLocally && Control->IsPressed(ACTION_MAP_ZOOM_OUT))
			Unknown40 = Wrap(Unknown40 - 1, 4);
		if (!GAMESTATE->PausedLocally && Control->IsPressed(ACTION_MUSIC_DOWN))
			AUDIOMGR->PreviousSong();
		if (!GAMESTATE->PausedLocally && Control->IsPressed(ACTION_MUSIC_UP))
			AUDIOMGR->NextSong();

		if (Flags & (FLAG_WEIGHT_TRANSFER | FLAG_DRIFT)) {
			float pitch = Control->GetValue(ACTION_ANALOG_STEER_UP_DN);
			if (Control->GetValue(ACTION_STEER_UP) != 0.0f)
				pitch += 1.0f;
			if (Control->GetValue(ACTION_STEER_DOWN) != 0.0f)
				pitch -= 1.0f;
			if (SteerRate > 0.0f && !(Flags & FLAG_DRIFT))
				Approach(Pitch, pitch, SteerRate, datTimeManager::GetSeconds());
			else
				Pitch = pitch;

			float roll = Control->GetValue(ACTION_ANALOG_STEER);
			if (Control->GetValue(ACTION_STEER_RIGHT) != 0.0f)
				roll += 1.0f;
			if (Control->GetValue(ACTION_STEER_LEFT) != 0.0f)
				roll -= 1.0f;
			if (SteerRate > 0.0f && !(Flags & FLAG_DRIFT))
				Approach(Roll, roll, SteerRate, datTimeManager::GetSeconds());
			else
				Roll = roll;
		} else {
			Pitch = 0.0f;
			Roll = 0.0f;
		}

		if (!automatic) {
			if (Control->IsPressed(ACTION_SHIFT_UP))
				Flags |= FLAG_SHIFT_UP;
			else if (Control->IsPressed(ACTION_SHIFT_DOWN))
				Flags |= FLAG_SHIFT_DOWN;
			else
				Flags &= ~(FLAG_SHIFT_UP | FLAG_SHIFT_DOWN);
			if (Flags & FLAG_SHIFT_UP)
				CarSim->Transmission->Upshift();
			else if (Flags & FLAG_SHIFT_DOWN)
				CarSim->Transmission->Downshift();
		}
		Gear = CarSim->Transmission->CurrentGear;

		if (!CurrentRace.Unknown159) {
			Car->GetSim()->SetGear(Direction);
			Car->GetSim()->Steering = Steering;
			Car->GetSim()->Throttle = Throttle;
			Car->GetSim()->Brakes = Brakes;
			Car->GetSim()->Handbrake = Handbrake;
			if (!automatic)
				Car->GetSim()->Transmission->SetCurrentGear(Gear);
			Car->GetModel()->SetHeadlights((Flags & FLAG_HEADLIGHTS) != 0);
			if (RACESTATE->State < 6 && !GAMESTATE->SimulationPaused)
				Car->GetAudio()->SetHorn((Flags & FLAG_HORN) != 0);
			if ((Flags & FLAG_TURBO) && Car->GetSim()->SSTurbo)
				Car->GetSim()->SSTurbo->Activate();
			if ((Flags & FLAG_NITRO) && Car->GetSim()->Nitro)
				Car->GetSim()->Nitro->Activate();
			if ((Flags & FLAG_POWERUP) && Car->Pickups)
				Car->Pickups->UsePowerup((Flags & FLAG_POWERUP_BACKWARDS) != 0);
		}
	}
	mcInput::Virtual48();
	Synchronize();
}
