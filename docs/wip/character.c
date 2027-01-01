// 10 variants: ours keeps the constant 0 in ebp, retail does not and has the shaders in ebx and i in ebp
// 0x004D87E0
void mcRider::LoadPaints(gfxModel *model, const char *name, bool isPlayer)
{
	if (!model)
		return;
	gfxShader **shaders = model->Shaders;
	char playerName[80];
	if (isPlayer)
		formatf(playerName, sizeof(playerName), "%s_player", name);
	else
		formatf(playerName, sizeof(playerName), "%s_rider", name);
	PlayerTexture = gfxGetTexture(playerName, true, false);
	for (int i = 0; i < model->ShaderCount; i++) {
		gfxTexture *texture = shaders[i]->Texture0;
		bool palettized = false;
		if (!texture)
			continue;
		OwnTexture = texture;
		if (PlayerTexture) {
			shaders[i]->Texture0 = PlayerTexture;
			texture = PlayerTexture;
		}
		if (!texture)
			continue;
		int magic;
		const char *textureName;
		if (CurrentRace.UseResources && (textureName = FUN_00615130(texture, &magic)) != 0)
			palettized = true;
		else if ((textureName = texture->Name) == 0)
			continue;

		char buffer[64];
		strncpy(buffer, textureName, sizeof(buffer) - 1);
		char *caret = strrchr(buffer, '^');
		if (caret)
			*caret = 0;
		unsigned char paint;
		for (paint = 0; paint < MaxPaints; paint++) {
			char paintName[256];
			formatf(paintName, sizeof(paintName), "%s-%c", buffer, 'a' + paint);
			if (palettized) {
				if (FUN_00614ef0(paintName, MAKE_MAGIC('P', 'A', 'L', '0')))
					Paints[paint] = gfxLoadPalettizedTexture(paintName, true, true);
				else
					Paints[paint] = 0;
			} else {
				Paints[paint] = gfxGetTexture(paintName, true, true);
			}
			if (!Paints[paint])
				break;
			Paints[paint]->Unknown00 = 1;
		}
		if (paint > 0) {
#line 1953
			TextureName = StringDuplicate(buffer, __FILE__, __LINE__);
			CurrentTexture = OwnTexture;
			NumPaints = paint;
			shaders[i]->Texture0 = Paints[0];
		}
	}
}

// 10 variants: only the order of the squares in the length of the normal differs
// 0x004D8150
bool mcRider::Virtual30(phImpact *impact, phInst *other)
{
	if (Ragdoll) {
		if (Animation && PHLEVEL->States[other->LevelIndex] == phLevel::STATE_FIXED) {
			// The average of the normals, or the first one if they point against each other.
			const Vector3 &first = impact->Contacts[0].Normal;
			Vector3 normal = first;
			int i;
			for (i = 1; i < impact->NumContacts; i++)
				normal.Add(impact->Contacts[i].Normal);
			if (i > 1) {
				float mag = normal.Mag();
				if (mag > 0.001f)
					normal.Scale(1.0f / mag);
				else
					normal = first;
			}
			Up.Negate(normal);
			if (Action == CRASH_FLYING || Action == FLY_OVER || Action == FLY_FRONT || Action == FLY_BACK || Action == FLY_LEFT || Action == FLY_RIGHT) {
				if (Action == FLY_OVER)
					SetAction(IMPACT_OVER, PLAY_HOLD);
				else if (Action == FLY_FRONT)
					SetAction(IMPACT_FRONT, PLAY_HOLD);
				else if (Action == FLY_BACK)
					SetAction(IMPACT_BACK, PLAY_HOLD);
				else if (Action == FLY_LEFT)
					SetAction(IMPACT_LEFT, PLAY_HOLD);
				else if (Action == FLY_RIGHT)
					SetAction(IMPACT_RIGHT, PLAY_HOLD);
				else
					SetAction(CRASH_CRINGE, PLAY_ONCE);
				WipeoutSound->Play(AUDIOMGR->CarImpactGroup);
				return true;
			}
		}
	} else if (!Animation && CarSim->Mode == vehCarSim::MODE_DRIVE) {
		Vector3 impulse(impact->GetTotalImpulse(CarSim->GetInst()));
		float mag = impulse.Mag();
		if (mag < 500.0f)
			return false;
		if (CarSim->Speed < 5.0f)
			return false;
		const phInst *inst = CarSim->GetInst();
		float side = impulse.Dot(inst->Matrix.a);
		if (mag > 700.0f) {
			if (impulse.Dot(inst->Matrix.c) > 560.0f) {
				if (Steer != STEER_FORWARD && NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_FORWARD;
					BlendRate = 6.0f;
				}
			} else if (side > 70.0f) {
				if (NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_LEFT;
					BlendRate = 4.0f;
				}
			} else if (side < -70.0f) {
				if (NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_RIGHT;
					BlendRate = 4.0f;
				}
			} else {
				if (NextSteer != STEER_SLOW && NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_SLOW;
					BlendRate = 4.0f;
				}
			}
		}
		if (other && (other->GetArchetype()->TypeFlags & 0x200)) {
			if (fabsf(side) > 350.0f)
				SetAction(IMPACT_LEG_FLAIL, PLAY_ONCE);
			else if (side > 70.0f)
				SetAction(IMPACT_ARM_LEFT, PLAY_ONCE);
			else if (side < -70.0f)
				SetAction(IMPACT_ARM_RIGHT, PLAY_ONCE);
		}
	}
	return true;
}

// 10 variants, same size; the only difference is the last product of the dot product in speed: retail loads Matrix.c.x and multiplies with
// Velocity.x, ours the other way round. Velocity.Dot(Matrix.c) and a named reference to the matrix were worse. The order of such a product
// also changes with the variables that are declared around it.
#include "data/random.h"
#include "data/timemgr.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/cargyro.h"
#include "mcgame/input.h"
#include "vector/mathutil.h"
#include "vehicle/transmission.h"

// 0x004D9AB0
void mcRider::Update()
{
	vehDriver::Update();
	if (!Model || (Flags & FLAG_ACTIVE) || !Unknown238)
		return;

	if (!Ragdoll) {
		float speed = -CarSim->GetMatrix().c.Dot(CarSim->GetICS()->Velocity);

		if (!Animation) {
			if (Steer == STEER_STOP && CarSim->Steering == 0.0f && CarSim->Throttle == 0.0f)
				IdleTime += datTimeManager::GetSeconds();
			else
				IdleTime = 0.0f;
			if (CarSim->Transmission->CurrentGear == vehTransmission::GEAR_REVERSE && NextSteer == STEER_REVERSE) {
				SetAction(REVERSE, PLAY_ONCE);
			} else if (IdleTime > 10.0f) {
				int action = Random.irand(IDLE_LEAN_BACK, IDLE_FLIP_OFF);
				SetAction(action, PLAY_ONCE);
				IdleTime = 0.0f;
			} else if (CarSim->Transmission->GearTime < 0.1f && Animations[SHIFT]) {
				SetAction(SHIFT, PLAY_ONCE);
			} else if (CarSim->Brakes > 0.0f && Animations[BRAKE]) {
				SetAction(BRAKE, PLAY_HOLD);
			} else if (CarSim->Handbrake > 0.0f && Animations[HANDBRAKE]) {
				SetAction(HANDBRAKE, PLAY_HOLD);
			}
		} else if (Action != REVERSE && CarSim->Transmission->CurrentGear == vehTransmission::GEAR_REVERSE && NextSteer == STEER_REVERSE) {
			SetAction(REVERSE, PLAY_ONCE);
		} else if (Action == REVERSE) {
			if (CarSim->Transmission->CurrentGear != vehTransmission::GEAR_REVERSE)
				SetAction(NONE, PLAY_ONCE);
			else if (Frame == Animation->GetLastFrame())
				SetAction(REVERSE, PLAY_ONCE);
		} else if (Action == BRAKE) {
			if (CarSim->Brakes == 0.0f)
				SetAction(NONE, PLAY_ONCE);
		} else if (Action == HANDBRAKE) {
			if (CarSim->Handbrake == 0.0f)
				SetAction(NONE, PLAY_ONCE);
		} else if (Action == IDLE_LEAN_BACK || Action == IDLE_TURN_RIGHT || Action == IDLE_TURN_LEFT || Action == IDLE_FLIP_OFF) {
			if (CarSim->Throttle > 0.0f || fabsf(CarSim->Steering) > 0.0f)
				SetAction(NONE, PLAY_ONCE);
		}

		// What he blends to
		if (NextSteer == NONE) {
			switch (Steer) {
			case STEER_STOP:
				if (CarSim->Transmission->CurrentGear == vehTransmission::GEAR_REVERSE && speed < -1.0f) {
					NextSteer = STEER_REVERSE;
					BlendRate = 3.0f;
				} else if (CarSim->Burnout > 0.0f && CarSim->Handbrake > 0.0f) {
					NextSteer = STEER_BURNOUT;
					BlendRate = 2.0f;
				} else if (speed > 2.0f) {
					NextSteer = STEER_SLOW;
					BlendRate = 2.0f;
				}
				LeanRate = 5.0f;
				break;
			case STEER_SLOW:
				if (Input->GetFlag(mcInput::FLAG_POWERUP_BACKWARDS)) {
					if (Input->Steering > 0.1f)
						NextSteer = STEER_LOOK_RIGHT;
					else
						NextSteer = STEER_LOOK_LEFT;
					BlendRate = 3.0f;
				} else if (CarSim->Burnout > 0.0f && CarSim->Handbrake > 0.0f) {
					NextSteer = STEER_BURNOUT;
					BlendRate = 3.0f;
				} else if (speed > 5.0f) {
					NextSteer = STEER_MED;
					BlendRate = 2.0f;
				} else if (speed <= 1.0f) {
					NextSteer = STEER_STOP;
					BlendRate = 3.0f;
				}
				LeanRate = 5.0f;
				break;
			case STEER_MED:
				if (Input->GetFlag(mcInput::FLAG_POWERUP_BACKWARDS)) {
					if (Input->Steering > 0.1f)
						NextSteer = STEER_LOOK_RIGHT;
					else
						NextSteer = STEER_LOOK_LEFT;
					BlendRate = 4.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && !(CarSim->Locked & vehCarSim::LOCKED_GYRO) && CarSim->AirTime > 0.25f && fabsf(Input->Roll) > 0.5f) {
					NextSteer = STEER_AIR_ROLL;
					BlendRate = 5.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && !(CarSim->Locked & vehCarSim::LOCKED_GYRO) && CarSim->AirTime > 0.25f && Input->Pitch < -0.5f) {
					NextSteer = STEER_AIR_BRAKE;
					BlendRate = 5.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && CarSim->Throttle > 0.0f && fabsf(Input->Roll) <= 0.5f && Input->Pitch < -0.5f && speed > 20.0f) {
					NextSteer = STEER_DUCK;
					BlendRate = 2.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && CarSim->Throttle > 0.0f && fabsf(Input->Roll) <= 0.5f && Input->Pitch > 0.5f) {
					NextSteer = STEER_WHEELIE;
					BlendRate = 3.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && CarSim->Brakes > 0.0f && fabsf(Input->Roll) <= 0.5f && Input->Pitch < 0.5f) {
					NextSteer = STEER_BRAKE;
					BlendRate = 5.0f;
				} else if (speed > 20.0f && CarSim->Throttle > 0.0f && CarSim->Brakes == 0.0f) {
					NextSteer = STEER_FAST;
					BlendRate = 2.0f;
				} else if (speed <= 5.0f) {
					NextSteer = STEER_SLOW;
					BlendRate = 2.0f;
				}
				LeanRate = 2.5f;
				break;
			case STEER_FAST:
				if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && !(CarSim->Locked & vehCarSim::LOCKED_GYRO) && CarSim->AirTime > 0.25f && fabsf(Input->Roll) > 0.5f) {
					NextSteer = STEER_AIR_ROLL;
					BlendRate = 5.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && !(CarSim->Locked & vehCarSim::LOCKED_GYRO) && CarSim->AirTime > 0.25f && Input->Pitch < -0.5f) {
					NextSteer = STEER_AIR_BRAKE;
					BlendRate = 5.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && CarSim->Brakes > 0.0f && fabsf(Input->Roll) <= 0.5f && Input->Pitch < 0.5f) {
					NextSteer = STEER_BRAKE;
					BlendRate = 5.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && CarSim->Throttle > 0.0f && fabsf(Input->Roll) <= 0.5f && Input->Pitch > 0.5f) {
					NextSteer = STEER_WHEELIE;
					BlendRate = 3.0f;
				} else if (Input->GetFlag(mcInput::FLAG_POWERUP_BACKWARDS)) {
					if (Input->Steering > 0.1f)
						NextSteer = STEER_LOOK_RIGHT;
					else
						NextSteer = STEER_LOOK_LEFT;
					BlendRate = 5.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && CarSim->Throttle > 0.0f && fabsf(Input->Roll) <= 0.5f && Input->Pitch < -0.5f && speed > 20.0f) {
					NextSteer = STEER_DUCK;
					BlendRate = 3.0f;
				} else if (CarSim->Throttle == 0.0f && CarSim->Brakes > 0.0f) {
					NextSteer = STEER_MED;
					BlendRate = 5.0f;
				} else if (speed <= 15.0f) {
					NextSteer = STEER_MED;
					BlendRate = 2.0f;
				}
				LeanRate = 2.5f;
				break;
			case STEER_DUCK:
				if (Input->GetFlag(mcInput::FLAG_POWERUP_BACKWARDS)) {
					if (Input->Steering > 0.1f)
						NextSteer = STEER_LOOK_RIGHT;
					else
						NextSteer = STEER_LOOK_LEFT;
					BlendRate = 4.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && !(CarSim->Locked & vehCarSim::LOCKED_GYRO) && CarSim->AirTime > 0.25f && fabsf(Input->Roll) > 0.5f) {
					NextSteer = STEER_AIR_ROLL;
					BlendRate = 5.0f;
				} else if (Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) && !(CarSim->Locked & vehCarSim::LOCKED_GYRO) && CarSim->AirTime > 0.25f && Input->Pitch < -0.5f) {
					NextSteer = STEER_AIR_BRAKE;
					BlendRate = 5.0f;
				} else if (!Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) || CarSim->AirTime > 0.25f || Input->Pitch > -0.5f || speed <= 20.0f) {
					NextSteer = STEER_FAST;
					BlendRate = 2.0f;
				}
				LeanRate = 2.0f;
				break;
			case STEER_BRAKE:
				if (speed < 1.0f) {
					NextSteer = STEER_STOP;
					BlendRate = 3.0f;
				} else if (CarSim->Brakes == 0.0f && speed <= 15.0f) {
					NextSteer = STEER_SLOW;
					BlendRate = 3.0f;
				} else if (CarSim->Brakes == 0.0f && speed > 15.0f) {
					NextSteer = STEER_MED;
					BlendRate = 3.0f;
				}
				LeanRate = 2.0f;
				break;
			case STEER_WHEELIE:
				if (!Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) || fabsf(Input->Roll) > 0.99f || Input->Pitch < -0.5f || CarSim->Throttle == 0.0f) {
					NextSteer = STEER_MED;
					BlendRate = 3.0f;
				}
				LeanRate = 2.0f;
				break;
			case STEER_BURNOUT:
				if (CarSim->Handbrake <= 0.0f) {
					if (CarSim->Speed < 1.0f) {
						NextSteer = STEER_STOP;
						BlendRate = 5.0f;
					} else {
						NextSteer = STEER_MED;
						BlendRate = 2.0f;
					}
				}
				LeanRate = 2.0f;
				break;
			case STEER_LOOK_RIGHT:
			case STEER_LOOK_LEFT:
				if (!Input->GetFlag(mcInput::FLAG_POWERUP_BACKWARDS)) {
					if (speed > 20.0f && CarSim->Throttle > 0.0f && CarSim->Brakes == 0.0f) {
						NextSteer = STEER_FAST;
						BlendRate = 5.0f;
					} else if (speed <= 5.0f) {
						NextSteer = STEER_SLOW;
						BlendRate = 5.0f;
					} else {
						NextSteer = STEER_MED;
						BlendRate = 5.0f;
					}
				} else if (Steer == STEER_LOOK_LEFT && Lean > 0.45f) {
					NextSteer = STEER_LOOK_RIGHT;
					BlendRate = 3.0f;
				} else if (Steer == STEER_LOOK_RIGHT && Lean < -0.45f) {
					NextSteer = STEER_LOOK_LEFT;
					BlendRate = 3.0f;
				}
				LeanRate = 2.5f;
				break;
			case STEER_REVERSE:
				if (CarSim->Transmission->CurrentGear != vehTransmission::GEAR_REVERSE) {
					NextSteer = STEER_STOP;
					BlendRate = 3.0f;
				}
				LeanRate = 5.0f;
				break;
			case STEER_FORWARD:
			case STEER_RIGHT:
			case STEER_LEFT:
				if (speed > 20.0f && CarSim->Throttle > 0.0f && CarSim->Brakes == 0.0f) {
					NextSteer = STEER_FAST;
					BlendRate = 2.0f;
				} else if (speed > 5.0f) {
					NextSteer = STEER_MED;
					BlendRate = 2.0f;
				} else {
					NextSteer = STEER_SLOW;
					BlendRate = 2.0f;
				}
				LeanRate = 2.5f;
				break;
			case STEER_AIR_BRAKE:
			case STEER_AIR_ROLL:
				if (!Input->GetFlag(mcInput::FLAG_WEIGHT_TRANSFER) || CarSim->AirTime <= 0.0f) {
					if (speed > 20.0f && CarSim->Throttle > 0.0f && CarSim->Brakes == 0.0f) {
						NextSteer = STEER_FAST;
						BlendRate = 5.0f;
					} else if (speed > 5.0f) {
						NextSteer = STEER_MED;
						BlendRate = 5.0f;
					} else {
						NextSteer = STEER_SLOW;
						BlendRate = 5.0f;
					}
				}
				LeanRate = 1.0f;
				break;
			}
		} else {
			if (BlendRate > 0.0f)
				Blend += datTimeManager::GetSeconds() * BlendRate;
			else
				Blend = 1.0f;
			if (Blend >= 1.0f) {
				Steer = NextSteer;
				Blend = 0.0f;
				NextSteer = NONE;
			}
		}

		// The lean, which chooses the frames
		mcBikeGyro *gyro = (mcBikeGyro *)CarSim->Damage->Car->Gyro;
		float lean = Input->GetSteering() * 0.5f;
		if (!gyro->PitchSign && Input->GetRoll() != 0.0f)
			lean = (Sign(Input->GetRoll()) + Input->GetRoll()) * 0.5f;
		float wobble = gyro->WobbleTime / gyro->BrakeWobbleFrequency;
		if (wobble >= 0.0f)
			lean = Clamp(lean - (wobble - 0.5f) * 0.5f, -1.0f, 1.0f);
		if (Steer == STEER_BURNOUT || NextSteer == STEER_BURNOUT) {
			float limit = Clamp(powf(CarSim->GetICS()->AngVelocity.y * 0.25f, 2.0f), -1.0f, 1.0f);
			lean = Clamp(lean, -limit, limit);
		}
		Approach(Lean, lean, LeanRate, datTimeManager::GetSeconds());

		crAnimation *steer = SteerAnimations[Steer];
		crAnimation *nextSteer = NextSteer != NONE ? SteerAnimations[NextSteer] : 0;
		if (!steer)
			return;
		int count = steer->FrameCount;
		int nextCount = 0;
		if (nextSteer)
			nextCount = nextSteer->FrameCount;

		int index, nextIndex;
		float phase, fraction, nextFraction;
		if (Steer != STEER_LOOK_LEFT && Steer != STEER_LOOK_RIGHT && Steer != STEER_LEFT && Steer != STEER_RIGHT && Steer != STEER_REVERSE)
			phase = fabsf(Lean);
		else
			phase = (Lean + 1.0f) * 0.5f;
		phase *= count - 1;
		index = (int)phase;
		if (index < 0)
			index = 0;
		else if (index > count - 1)
			index = count - 1;
		fraction = phase - index;

		if (nextSteer) {
			if (NextSteer != STEER_LOOK_LEFT && NextSteer != STEER_LOOK_RIGHT && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT
				&& NextSteer != STEER_REVERSE)
				phase = fabsf(Lean);
			else
				phase = (Lean + 1.0f) * 0.5f;
			phase *= nextCount - 1;
			nextIndex = (int)phase;
			if (nextIndex < 0)
				nextIndex = 0;
			else if (nextIndex > nextCount - 1)
				nextIndex = nextCount - 1;
			nextFraction = phase - nextIndex;
		} else {
			nextFraction = 0.0f;
			nextIndex = 0;
		}

		int values = steer->ValueCount;
		crTempAnimFrame frame(values, (short *)_alloca(crAnimFrame::RoundUp(values) * sizeof(short)));
		if (index < count - 1) {
			crTempAnimFrame from(values, (short *)_alloca(crAnimFrame::RoundUp(values) * sizeof(short)));
			if (fraction < 0.01f)
				from = steer->Frames[index];
			else if (fraction > 0.99f)
				from = steer->Frames[index + 1];
			else
				from.Blend(fraction, steer->Frames[index], steer->Frames[index + 1]);
			MirrorSteering(from, Steer, NONE);
			if (nextSteer) {
				crTempAnimFrame to(values, (short *)_alloca(crAnimFrame::RoundUp(values) * sizeof(short)));
				if (nextFraction < 0.01f)
					to = nextSteer->Frames[nextIndex];
				else if (nextFraction > 0.99f)
					to = nextSteer->Frames[nextIndex + 1];
				else
					to.Blend(nextFraction, nextSteer->Frames[nextIndex], nextSteer->Frames[nextIndex + 1]);
				MirrorSteering(to, NextSteer, NONE);
				if (Blend < 0.01f)
					frame = from;
				else if (Blend > 0.99f)
					frame = to;
				else
					frame.Blend(Blend, from, to);
			} else {
				frame = from;
			}
		} else {
			if (nextSteer) {
				if (Blend < 0.01f)
					frame = steer->Frames[index];
				else if (Blend > 0.99f)
					frame = nextSteer->Frames[nextIndex];
				else
					frame.Blend(Blend, steer->Frames[index], nextSteer->Frames[nextIndex]);
			} else {
				frame = steer->Frames[index];
			}
			MirrorSteering(frame, Steer, NextSteer);
		}

		if (Animation) {
			short last = Animation->FrameCount - 1;
			if (PlayMode == PLAY_BACKWARD) {
				if (Frame < 0)
					SetAction(NONE, PLAY_ONCE);
			} else if (Frame == last && FrameStep > 0) {
				switch (PlayMode) {
				case PLAY_ONCE:
					SetAction(NONE, PLAY_ONCE);
					break;
				case PLAY_HOLD:
					Frame = last;
					FrameStep = 0;
					break;
				case PLAY_LOOP:
					Frame = 0;
					FrameStep = 0;
					break;
				}
			}
		}
		if (Animation) {
			short last = Animation->FrameCount - 1;
			int actionValues = Animation->ValueCount;
			crTempAnimFrame from(actionValues, (short *)_alloca(crAnimFrame::RoundUp(actionValues) * sizeof(short)));
			crTempAnimFrame to(actionValues, (short *)_alloca(crAnimFrame::RoundUp(actionValues) * sizeof(short)));
			if (Action != IDLE_LEAN_BACK && Action != IDLE_TURN_RIGHT && Action != IDLE_TURN_LEFT && Action != IDLE_FLIP_OFF) {
				if (FramesPerPose == 1) {
					frame.CopyAbove(Animation->Frames[Frame], 0.001f);
				} else if (Frame != last && FrameStep != 0) {
					from = Animation->Frames[Frame];
					to = Animation->Frames[Frame + 1];
					crTempAnimFrame blend(actionValues, (short *)_alloca(crAnimFrame::RoundUp(actionValues) * sizeof(short)));
					blend.Blend((float)FrameStep / FramesPerPose, from, to);
					frame.CopyAbove(blend, 0.001f);
				} else {
					frame.CopyAbove(Animation->Frames[Frame], 0.001f);
				}
			} else {
				if (FramesPerPose == 1) {
					frame = Animation->Frames[Frame];
				} else if (Frame != last && FrameStep != 0) {
					from = Animation->Frames[Frame];
					to = Animation->Frames[Frame + 1];
					frame.Blend((float)FrameStep / FramesPerPose, from, to);
				} else {
					frame = Animation->Frames[Frame];
				}
			}
			MirrorAction(frame);
			if (PlayMode == PLAY_BACKWARD) {
				if (Frame > 0) {
					FrameStep--;
					if (FrameStep == 0) {
						Frame--;
						FrameStep = FramesPerPose;
					}
				}
			} else if (Frame <= last) {
				FrameStep++;
				if (FrameStep == FramesPerPose) {
					Frame++;
					FrameStep = 0;
				}
			}
		}
		frame.Pose(*Skeleton, true);
		Skeleton->Update();

		// At the end of the fall from the bike the ragdoll takes over.
		if (Animation && (Action == EJECT_OVER || Action == EJECT_FRONT || Action == EJECT_BACK || Action == EJECT_LEFT || Action == EJECT_RIGHT)
			&& Frame == Animation->GetLastFrame() && FrameStep > 0) {
			ActivateRagdoll();
			if (!Ragdoll)
				return;
			if (Action == EJECT_OVER)
				SetAction(FLY_OVER, PLAY_HOLD);
			else if (Action == EJECT_FRONT)
				SetAction(FLY_FRONT, PLAY_HOLD);
			else if (Action == EJECT_BACK)
				SetAction(FLY_BACK, PLAY_HOLD);
			else if (Action == EJECT_LEFT)
				SetAction(FLY_LEFT, PLAY_HOLD);
			else if (Action == EJECT_RIGHT)
				SetAction(FLY_RIGHT, PLAY_HOLD);
			else
				SetAction(CRASH_FLYING, PLAY_LOOP);
		}
	} else {
		// Ten times the inertia, so that he does not spin too fast.
		phArchetypePhys *archetype = (phArchetypePhys *)Ragdoll->Archetype;
		archetype->CalcAngInertia();
		Vector3 angInertia = archetype->GetAngInertia();
		angInertia.Scale(10.0f);
		archetype->SetAngInertia(angInertia);
		phInertialCS *linkedICS = Ragdoll->InertialCS;
		linkedICS->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());

		// He turns upright.
		Matrix34 matrix = Ragdoll->Collider.InertialCS->GetMatrix();
		Up.Approach(YAXIS, 1.0f, datTimeManager::GetSeconds());
		matrix.b.Approach(Up, 5.0f, datTimeManager::GetSeconds());
		matrix.b.Normalize();
		matrix.a.Cross(matrix.b, matrix.c);
		matrix.a.Normalize();
		matrix.c.Cross(matrix.a, matrix.b);
		matrix.c.Normalize();
		Ragdoll->Collider.InertialCS->SetMatrix(matrix);

		if (Animation) {
			unsigned short count = Animation->FrameCount;
			short last = count - 1;
			if (Animation == Animations[CRASH_CRINGE]) {
				if (Frame == last && FrameStep > 0)
					SetAction(CRASH_TWITCH, PLAY_LOOP);
			} else if (Action == CRASH_TWITCH || Action == IMPACT_OVER || Action == IMPACT_FRONT || Action == IMPACT_BACK || Action == IMPACT_LEFT
				|| Action == IMPACT_RIGHT) {
				phInertialCS *inertialCS = Ragdoll->Collider.InertialCS;
				Vector3 velocity;
				velocity.Set(inertialCS->Velocity);
				if (velocity.Mag2() < 5.0f && Frame == count - 1) {
					velocity.Set(inertialCS->AngVelocity);
					if (velocity.Mag2() < 5.0f) {
						if (Action == IMPACT_OVER)
							SetAction(FINISH_OVER, PLAY_HOLD);
						else if (Action == IMPACT_FRONT)
							SetAction(FINISH_FRONT, PLAY_HOLD);
						else if (Action == IMPACT_BACK)
							SetAction(FINISH_BACK, PLAY_HOLD);
						else if (Action == IMPACT_LEFT)
							SetAction(FINISH_LEFT, PLAY_HOLD);
						else if (Action == IMPACT_RIGHT)
							SetAction(FINISH_RIGHT, PLAY_HOLD);
						else if (Ragdoll->Inst->Matrix.b.y < 0.0f)
							SetAction(CRASH_CRINGE, PLAY_BACKWARD);
						else
							SetAction(CRASH_SIT_UP, PLAY_HOLD);
					}
				}
			}
			if (PlayMode == PLAY_BACKWARD) {
				if (Frame < 0)
					SetAction(NONE, PLAY_ONCE);
			} else if (Frame == last && FrameStep > 0) {
				switch (PlayMode) {
				case PLAY_ONCE:
					SetAction(NONE, PLAY_ONCE);
					break;
				case PLAY_HOLD:
					Frame = last;
					FrameStep = 0;
					break;
				case PLAY_LOOP:
					Frame = 0;
					FrameStep = 0;
					break;
				}
			}
		}
		if (Animation) {
			int last = Animation->FrameCount - 1;
			crTempAnimFrame frame(Animation->ValueCount, (short *)_alloca(crAnimFrame::RoundUp(Animation->ValueCount) * sizeof(short)));
			if (FramesPerPose == 1) {
				frame = Animation->Frames[Frame];
			} else if (Frame != last && FrameStep != 0) {
				crTempAnimFrame from(Animation->ValueCount, (short *)_alloca(crAnimFrame::RoundUp(Animation->ValueCount) * sizeof(short)));
				crTempAnimFrame to(Animation->ValueCount, (short *)_alloca(crAnimFrame::RoundUp(Animation->ValueCount) * sizeof(short)));
				from = Animation->Frames[Frame];
				to = Animation->Frames[Frame + 1];
				frame.Blend((float)FrameStep / FramesPerPose, from, to);
			} else {
				frame = Animation->Frames[Frame];
			}
			if (PlayMode == PLAY_BACKWARD) {
				if (Frame > 0) {
					FrameStep--;
					if (FrameStep == 0) {
						Frame--;
						FrameStep = FramesPerPose;
					}
				}
			} else if (Frame <= last) {
				FrameStep++;
				if (FrameStep == FramesPerPose) {
					Frame++;
					FrameStep = 0;
				}
			}
			MirrorAction(frame);
			frame.Pose(*Skeleton, true);
		}
		Skeleton->Update();
		Ragdoll->Update(*Skeleton);
	}
}
