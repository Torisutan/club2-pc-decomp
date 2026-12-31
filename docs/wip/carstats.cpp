// Not matched yet: the car stats bars of the front end, for src/mcfe/carstats.cpp.
#include "mcfe/carstats.h"
#include "data/timemgr.h"
#include "mcfe/hub.h"
#include "mcgame/progressmanager.h"
#include "vector/mathutil.h"

// The set of pictures of the menu where the player chooses a car. Our name.
enum { PicturesCar = 2 };

// The code is the same but for what the compiler merges. In retail the code of FADING_IN_AGAIN that goes on to FADING_OUT is that of
// FADING_IN, ours is the other way round. In retail HIDDEN, FADING_OUT_AGAIN and WAITING share "FadeStart = time" at their end. Ours
// shares the end of FADING_OUT with WAITING instead: the opacities, the values and FadeStart. Ten versions were tried.
// 0x00448840
void mcFeCarStats::Update()
{
	uiVisual::Update();
	if (!IsActive() || !IsVisible())
		return;
	float time = datTimeManager::GetElapsedTime();
	int selection = MainSelection->GetInteger();
	int pictures = FlowControl->CurrentGroup->Pictures;
	int vehicle = VehiclePictures->GetCurrent();

	switch (State) {
	case STATE_HIDDEN:
		if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar) {
			State = STATE_WAITING;
			FadeStart = time;
		}
		break;
	case STATE_SHOWN:
		if (selection != mcFEHub::SELECTION_CAREER || pictures != PicturesCar || Hidden) {
			FadeStart = time;
			GrowStart = time;
			LastSpeed = Speed;
			LastHandling = Handling;
			LastAcceleration = Acceleration;
			State = STATE_FADING_OUT;
			if (LogoState == LOGO_FADING_IN) {
				LogoState = LOGO_FADING_OUT;
				LogoStart = time - (1.0f - (time - LogoStart) / EquipBlurbFade) * EquipBlurbFade;
			}
		}
		break;
	case STATE_FADING_OUT_AGAIN: {
		float t = 1.0f - (time - FadeStart) / FadeLength * 0.5f;
		if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar && !Hidden) {
			FadeStart = time - (1.0f - t) * FadeLength;
			State = STATE_FADING_IN_AGAIN;
		} else if (t < 0.0f) {
			State = STATE_FADING_IN_AGAIN;
			Opacity = 0.0f;
			FadeStart = time;
		} else
			Opacity = Min(t, 1.0f);
		break;
	}
	case STATE_FADING_IN_AGAIN: {
		float t = (time - FadeStart) / FadeLength * 0.5f;
		if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar && !Hidden) {
			if (t > 1.0f) {
				State = STATE_SHOWN;
				Opacity = 1.0f;
			} else
				Opacity = Max(t, 0.0f);
		} else {
			State = STATE_FADING_OUT;
			FadeStart = time - (1.0f - t) * FadeLength;
		}
		break;
	}
	case STATE_FADING_IN: {
		float t = (time - FadeStart) / FadeLength;
		if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar && !Hidden) {
			if (t > 1.0f) {
				State = STATE_SHOWN;
				Opacity = 1.0f;
			} else
				Opacity = Max(t, 0.0f);
		} else {
			State = STATE_FADING_OUT;
			FadeStart = time - (1.0f - t) * FadeLength;
		}
		break;
	}
	case STATE_FADING_OUT: {
		float t = 1.0f - (time - FadeStart) / FadeLength;
		if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar && t < 0.0f && !Hidden) {
			State = STATE_FADING_OUT_AGAIN;
			LogoState = LOGO_HIDDEN;
			FadeStart = time - (1.0f - t) * FadeLength * 0.5f;
		} else if (t < 0.0f) {
			State = STATE_HIDDEN;
			LogoState = LOGO_HIDDEN;
			FadeStart = time;
			Opacity = 0.0f;
			Speed = Handling = Acceleration = 0.0f;
			LogoOpacity = 0.0f;
		} else
			Opacity = Min(t, 1.0f);
		break;
	}
	case STATE_WAITING:
		if ((time - FadeStart) / FadeDelay > 1.0f) {
			State = STATE_FADING_IN;
			GrowStart = time;
			Opacity = 0.0f;
			Speed = Handling = Acceleration = 0.0f;
			LastSpeed = LastHandling = LastAcceleration = 0.0f;
			LogoOpacity = 0.0f;
			FadeStart = time;
		}
		break;
	}

	if (Current != vehicle) {
		GrowStart = time;
		LastSpeed = Speed;
		LastHandling = Handling;
		LastAcceleration = Acceleration;
		if (vehicle != -1) {
			LastNitros = Nitros;
			if (PROGRESSMGR->Progress.IsBoostUnlocked())
				Nitros = Vehicles[vehicle].Nitros;
			else
				Nitros = 0;
			if (Current == -1)
				LastNitros = Nitros;
		} else
			LastNitros = Nitros;
	} else {
		float t = Max(0.0f, Min(1.0f, (time - GrowStart) / BarGrowTime));
		float speed = (vehicle == -1 ? 0.0f : Vehicles[vehicle].Speed) - LastSpeed;
		float handling = (vehicle == -1 ? 0.0f : Vehicles[vehicle].Handling) - LastHandling;
		float acceleration = (vehicle == -1 ? 0.0f : Vehicles[vehicle].Acceleration) - LastAcceleration;
		float grown = EaseOut(t);
		Speed = speed * grown + LastSpeed;
		Handling = handling * grown + LastHandling;
		Acceleration = acceleration * grown + LastAcceleration;
		if (LastNitros != Nitros)
			NitrosOpacity = 1.0f - EaseInOutAndBack(t);
		else
			NitrosOpacity = 1.0f;
		ShownNitros = t < 0.5f ? LastNitros : Nitros;
	}

	if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar && State == STATE_SHOWN || LogoState == LOGO_FADING_OUT) {
		if (Current != vehicle) {
			switch (LogoState) {
			case LOGO_SHOWN:
				LogoState = LOGO_FADING_OUT;
				LogoStart = time;
				break;
			case LOGO_HIDDEN:
				if (Current != -1) {
					LogoState = LOGO_FADING_IN;
					LogoVehicle = Current;
					LogoStart = time;
					LogoOpacity = 0.0f;
				}
				break;
			case LOGO_FADING_IN:
				LogoState = LOGO_FADING_OUT;
				LogoStart = time - (1.0f - (time - LogoStart) / EquipBlurbFade) * EquipBlurbFade;
				break;
			}
		} else {
			switch (LogoState) {
			case LOGO_HIDDEN:
				if (Current != -1) {
					LogoState = LOGO_FADING_IN;
					LogoVehicle = Current;
					LogoStart = time;
					LogoOpacity = 0.0f;
				}
				break;
			case LOGO_FADING_OUT: {
				float t = 1.0f - (time - LogoStart) / EquipBlurbFade;
				if (t < 0.0f) {
					LogoOpacity = 0.0f;
					LogoState = LOGO_HIDDEN;
				} else
					LogoOpacity = Min(t, 1.0f);
				break;
			}
			case LOGO_FADING_IN: {
				float t = (time - LogoStart) / EquipBlurbFade;
				if (t > 1.0f) {
					LogoOpacity = 1.0f;
					LogoState = LOGO_SHOWN;
				} else
					LogoOpacity = Max(t, 0.0f);
				break;
			}
			}
		}
	}
	Current = vehicle;
}
