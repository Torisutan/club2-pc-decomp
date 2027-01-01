// Close, not exact. Belongs in src/age/vehicle/wheel.c.
#include "vehicle/wheel.h"
#include "vehicle/sim.h"
#include "data/timemgr.h"
#include "ph/level.h"
#include "ph/material.h"
#include "ph/simulator.h"
#include "vector/mathutil.h"

float vehWheel::WeatherFriction = 1.0f;

// Our names.
static float MinNormalY = 0.17f; // on steeper ground the tires have no grip
static float BumpSpeedPower = 0.25f;
static float TireRelaxRate = 0.1f;	// 0x00673E58
extern const lvlMaterial *DefaultMaterial;

// Our names. These two are set elsewhere.
extern bool SuspensionPush; // 0x006C5210
extern bool SuspensionStop; // 0x006C5211

// 5 instructions: retail stores distance in its stack slot, ours keeps it in a register until the return. Tried: other names
// and groupings for the sum, Min() or ?: for the limit, doubles, reuse of the parameters, permute.py.
// The suspension displacement for an intersection at this distance along the probe.
// Round 7 (8 variants): *=, +=, and the sum the other way round give the same 5 lines.
// Round 9 (15 more): limit written with Min, with a return of its own, sums in statements of their own, the limit after distance: 5 lines at best.
// 0x0056D500
float vehWheel::FUN_0056d500(float distance, float cosAngle)
{
	float reach = Radius * 1.414f;
	float above = SuspensionLimit + 0.5f;
	float below = reach + SuspensionExtent;
	distance = (below + above) * distance + GroundDepth;
	float radius = Radius / cosAngle;
	if (radius > reach)
		radius = reach;
	return above + radius - distance;
}

// 26 instructions, all in the two sums for SuspensionForce and stiffening: retail loads SuspensionDisp before
// SuspensionStiffening and SuspensionSpring, ours the other way round. The branches and the stack frame are right. Writing
// -SuspensionExtent out each time is needed (a local for it is spilled). Tried: every operand order, locals, inline helpers, doubles,
// getters for SuspensionDisp and SuspensionStiffening, stiffening in two steps.
// 0x0056D560
void vehWheel::CalcSuspensionForce(float disp, bool hit, float cosAngle, float bumpRate)
{
	float oldDisp = SuspensionDisp;
	bool hanging;
	BottomedOut = false;
	if (!hit) {
		SuspensionDisp = -SuspensionExtent;
		hanging = true;
	} else {
		SuspensionDisp = disp;
		if (disp < -SuspensionExtent) {
			SuspensionDisp = -SuspensionExtent;
			bumpRate = 0.0f;
			hanging = true;
		} else {
			hanging = false;
		}
	}

	SuspensionRate = (SuspensionDisp - oldDisp) * datTimeManager::GetInvSeconds();
	float stiffening = SuspensionDisp * SuspensionStiffening + 1.0f;
	SuspensionForce = SuspensionDisp * SuspensionSpring * stiffening + (SuspensionRate + bumpRate) * SuspensionDamp + NormalLoad;
	if (SuspensionForce < 0.0f) {
		SuspensionForce = 0.0f;
		float rate = datTimeManager::GetSeconds() * SuspensionSpring;
		SuspensionDisp = (oldDisp * SuspensionDamp - rate * SuspensionExtent) / (rate + SuspensionDamp);
		SuspensionRate = (SuspensionDisp - oldDisp) * datTimeManager::GetInvSeconds();
		PushRate = 0.0f;
		return;
	}

	bool stopping = false;
	float stopForce = 0.0f;
	float stopRate = 0.0f;
	bool limited = true;
	if (SuspensionDisp > SuspensionLimit) {
		if (SuspensionStop) {
			float impulse = InertialCS->GetStoppingImpulse(ContactMatrix.b, VertVelocity, Contact.Position);
			if (impulse > 0.0f) {
				stopping = true;
				stopForce = datTimeManager::GetInvSeconds() * impulse * 0.25f;
				stopRate = -(SuspensionDampCoef / VertVelocity * stopForce);
			}
		}
		if (SuspensionPush) {
			Vector3 push;
			push.Scale(ContactMatrix.b, (SuspensionDisp - SuspensionLimit) * cosAngle);
			InertialCS->Push(push, Vector3(0.0f, 0.0f, 0.0f), -1);
		}
		BottomedOut = true;
	} else if (-SuspensionExtent > SuspensionDisp) {
		SuspensionDisp = -SuspensionExtent;
	} else {
		limited = false;
	}

	if (limited) {
		disp = SuspensionDisp;
		if (SuspensionDisp > SuspensionLimit)
			SuspensionDisp = SuspensionLimit;
		stiffening = SuspensionDisp * SuspensionStiffening + 1.0f;
		SuspensionRate = (SuspensionDisp - oldDisp) * datTimeManager::GetInvSeconds();
		SuspensionForce = disp * SuspensionSpring * stiffening + SuspensionRate * SuspensionDamp + NormalLoad;
	}
	if (limited || hanging) {
		PushRate = 0.0f;
		if (stopping) {
			SuspensionForce += stopForce;
			PushRate = stopRate;
		}
	} else {
		PushRate = (SuspensionSpring / cosAngle) * datTimeManager::GetSeconds() + stiffening * SuspensionDamp;
	}

	float maxForce = SuspensionClamp * NormalLoad;
	if (maxForce < SuspensionForce)
		SuspensionForce = maxForce;
}

// About 24 variants. Blocks, frame and size are right; 18 lines with registers masked. Left: the factor that is loaded first in AngVelocity * Radius
// (the first SlipVelocity) and in TireSpringLong * Radius, which of the two differences for GroundFriction comes first, and in maxSlope the division
// by OptimumSlipPercent before the one by speed and friction before the two Radius. From the first product on eax, ecx and edx are turned by one.
// Round 10: the slope that goes to *slope as a variable of its own, set in each branch beside the flag, gave retail's blocks (252 lines to 18).
// Tried for the rest without gain: the factors the other way round, Lerp and += for GroundFriction, maxSlope in two steps, a getter for Type.
// How the torque on this wheel follows from the speed of its axle: *slope is the change of the torque with the speed until
// the speed passes *limit, and *slipSlope after that.
// 0x0056EDE0
void vehWheel::ComputeDwtdw(float torque, float *slope, float *limit, float *slipSlope)
{
	const Matrix34 &matrix = CarSim ? CarSim->GetMatrix() : InertialCS->Matrix;

	bool steep = false;
	float cosAngle = 1.0f;
	if (Hit) {
		cosAngle = Contact.Normal.Dot(matrix.b);
		if (cosAngle < 0.0f || fabsf(Contact.Normal.y) < MinNormalY * 0.5f) {
			Hit = false;
		} else {
			ContactMatrix.d = Contact.Position;
			ContactMatrix.b = Contact.Normal;
			ContactMatrix.c.Cross(WheelMatrix.a, ContactMatrix.b);
			float mag2 = ContactMatrix.c.Mag2();
			if (mag2 >= 0.0f) {
				ContactMatrix.c.Scale(1.0f / sqrtf(mag2));
				ContactMatrix.a.Cross(ContactMatrix.b, ContactMatrix.c);
				if (fabsf(Contact.Normal.y) < MinNormalY)
					steep = true;
			} else {
				Hit = false;
			}
		}
	}

	if (Hit) {
		Vector3 velocity;
		InertialCS->GetLocalFilteredVelocity(Contact.Position, velocity);
		phCollider *collider = PHLEVEL->GetCollider(Contact.Inst->LevelIndex);
		if (collider) {
			Vector3 groundVelocity;
			if (collider->InertialCS)
				collider->InertialCS->GetLocalVelocity(Contact.Position, groundVelocity, Contact.Part);
			else
				groundVelocity.Zero();
			velocity.Subtract(groundVelocity);
		} else {
			Vector3 groundVelocity;
			Contact.Inst->GetLocalVelocity(Contact.Position, groundVelocity);
			velocity.Subtract(groundVelocity);
		}
		LatVelocity = velocity.Dot(ContactMatrix.a);
		Vector3 forward;
		forward.Negate(ContactMatrix.c);
		LongVelocity = velocity.Dot(forward);
		VertVelocity = velocity.Dot(ContactMatrix.b);
		SlipVelocity = AngVelocity * Radius + LongVelocity;

		const phMaterial *material = PHLEVEL->GetMaterial(&Contact);
		if (!material || material->Type != lvlMaterial::TYPE)
			material = DefaultMaterial;
		Material = static_cast<const lvlMaterial *>(material);

		float bumpRate = 0.0f;
		if (Material) {
			float oldBump = Bump;
			float speed = sqrtf(LatVelocity * LatVelocity + LongVelocity * LongVelocity);
			if (speed > 1.0f && BumpSpeedPower != 1.0f)
				speed = powf(speed, BumpSpeedPower);
			Bump = GetBumpDisplacement(speed);
			bumpRate = (Bump - oldBump) * datTimeManager::GetInvSeconds();
			GroundDrag = Material->GetDrag();
			GroundFriction = Material->GetFriction();
			GroundDepth = Material->GetDepth();
			GroundHeight = Material->GetHeight();
			GroundWidth = Material->GetWidth();
		} else {
			Bump = 0.0f;
			GroundDrag = 0.0f;
			GroundFriction = 1.0f;
			GroundDepth = 0.0f;
			GroundHeight = 0.0f;
			GroundWidth = 1.0f;
		}

		if (steep)
			GroundFriction = 0.0f;
		if (GroundFriction > 0.0f) {
			if (GroundEffect < 1.0f)
				GroundFriction = (1.0f - GroundEffect) * (1.0f - GroundFriction) + GroundFriction;
			else
				GroundFriction = GroundFriction / GroundEffect;
		}
		GroundFriction = WeatherFriction * GroundFriction;
		float friction = GroundFriction * StaticFric;

		float tilt = Min(WheelMatrix.c.Dot(ContactMatrix.c), ContactMatrix.a.Dot(WheelMatrix.a));
		CalcSuspensionForce(FUN_0056d500(Contact.Distance, tilt), true, cosAngle, bumpRate);

		float disp = SuspensionDisp - Radius;
		ContactMatrix.d.AddScaled(WheelMatrix.d, WheelMatrix.b, disp - GetVisualDispVert());

		float gripSlope = (datTimeManager::GetInvSeconds() * TireDampLong + TireSpringLong) * Radius * Radius;
		float speed = fabsf(LongVelocity);
		float maxSlope, tireSlope;
		bool grips;
		if (speed < 0.0000001f) {
			grips = true;
			tireSlope = gripSlope;
		} else {
			maxSlope = 1.0f / OptimumSlipPercent / speed * SuspensionForce * friction * Radius * Radius;
			if (gripSlope <= maxSlope) {
				grips = true;
				tireSlope = gripSlope;
			} else {
				grips = false;
				tireSlope = maxSlope;
			}
		}
		if (grips) {
			float slipSpeed = datTimeManager::GetInvSeconds() * SuspensionForce * friction / (TireSpringLong * Radius);
			if (torque < 0.0f) {
				if (-slipSpeed > AngVelocity) {
					*limit = -slipSpeed;
					*slipSlope = gripSlope;
				} else if (AngVelocity < slipSpeed) {
					*limit = slipSpeed;
					*slipSlope = 0.0f;
				} else {
					*limit = 1e8f;
					*slipSlope = gripSlope;
				}
			} else {
				if (slipSpeed < AngVelocity) {
					*limit = slipSpeed;
					*slipSlope = gripSlope;
				} else if (-slipSpeed < AngVelocity) {
					*limit = -slipSpeed;
					*slipSlope = 0.0f;
				} else {
					*limit = -1e9f;
					*slipSlope = gripSlope;
				}
			}
		} else {
			float rolling = -(LongVelocity / Radius);
			float low = (1.0f - OptimumSlipPercent) * rolling;
			float high = (OptimumSlipPercent + 1.0f) * rolling;
			float current = (1.0f - Clamp(SlipLong, -OptimumSlipPercent, OptimumSlipPercent)) * rolling;
			float nearSpeed, farSpeed;
			if (low > high) {
				nearSpeed = Max(rolling, current);
				farSpeed = Min(rolling, current);
			} else {
				nearSpeed = Min(rolling, current);
				farSpeed = Max(rolling, current);
			}
			if (torque < 0.0f) {
				if (LongVelocity > 0.0f) {
					if (farSpeed > AngVelocity) {
						*limit = farSpeed;
						*slipSlope = maxSlope;
					} else if (AngVelocity < low) {
						*limit = low;
						*slipSlope = 0.0f;
					} else {
						*limit = 1e11f;
						*slipSlope = maxSlope;
					}
				} else {
					if (AngVelocity < nearSpeed) {
						*limit = nearSpeed;
						*slipSlope = maxSlope;
					} else if (AngVelocity < high) {
						*limit = high;
						*slipSlope = 0.0f;
					} else {
						*limit = 1e11f;
						*slipSlope = maxSlope;
					}
				}
			} else {
				if (LongVelocity > 0.0f) {
					if (AngVelocity > nearSpeed) {
						*limit = nearSpeed;
						*slipSlope = maxSlope;
					} else if (AngVelocity > high) {
						*limit = high;
						*slipSlope = 0.0f;
					} else {
						*limit = -1e11f;
						*slipSlope = maxSlope;
					}
				} else {
					if (farSpeed < AngVelocity) {
						*limit = farSpeed;
						*slipSlope = maxSlope;
					} else if (AngVelocity > low) {
						*limit = low;
						*slipSlope = 0.0f;
					} else {
						*limit = -1e11f;
						*slipSlope = maxSlope;
					}
				}
			}
		}
		if (0.0f == *slipSlope)
			*slope = tireSlope;
		else
			*slope = 0.0f;
		if (SuspensionForce == 0.0f)
			Hit = false;
	}

	if (!Hit) {
		CalcSuspensionForce(-SuspensionExtent, false, 0.0f, 0.0f);
		*slipSlope = 0.0f;
		*slope = 0.0f;
		*limit = Sign(torque) * -1e10f;
		ContactMatrix.Set(WheelMatrix);
		ContactMatrix.d.SubtractScaled(WheelMatrix.b, Radius);
	}
}

// 19 variants, same size and frame. With registers and stack places masked the only difference is the last product of center.x: retail loads Matrix.a.x
// and multiplies with CenterOfMass.x, ours the other way round. Besides, the stack slots of ten float locals from latMove on are dealt out in another order.
// Tried for the product: InertialCS->Matrix, Dot3x3, TransformVector, a copy that is turned in place, CarSim->GetMatrix(), a reference to CenterOfMass.
// Compile it at its place in the file: alone it looks much worse.
// 0x0056DBC0
void vehWheel::Update()
{
	if (Hit) {
		OnGround = true;
		Vector3 offset;
		offset.Subtract(ContactMatrix.d, CarSim->GetInst()->Matrix.d);
		Vector3 center;
		const Matrix34 &matrix = InertialCS->GetMatrix();
		matrix.Transform3x3(CarSim->CenterOfMass, center);
		offset.Subtract(center);

		// What pushes the wheel out of the ground
		if (PushRate > 0.0f) {
			Vector3 push = ContactMatrix.b;
			push.Scale(PushRate);
			Matrix34 gradient;
			float xy = push.x * ContactMatrix.b.y;
			float xz = push.x * ContactMatrix.b.z;
			float yz = push.y * ContactMatrix.b.z;
			gradient.a.Set(push.x * ContactMatrix.b.x, xy, xz);
			gradient.b.Set(xy, push.y * ContactMatrix.b.y, yz);
			gradient.c.Set(xz, yz, push.z * ContactMatrix.b.z);
			gradient.d.Set(0.0f, 0.0f, 0.0f);
			if (SuspensionDisp < SuspensionLimit)
				push.Scale(ContactMatrix.b, SuspensionSpring * SuspensionRate * datTimeManager::GetSeconds());
			else
				push.Zero();
			InertialCS->ApplyContactForce(push, ContactMatrix.d, &gradient, &offset);
		}

		SlipVelocity = AngVelocity * Radius + LongVelocity;
		float wheelSpeed = AngVelocity * Radius;
		float absLat = fabsf(LatVelocity);
		float absLong = fabsf(LongVelocity);
		FUN_0056d4a0(&SlipLat, LatVelocity, LongVelocity);
		FUN_0056d4a0(&SlipLong, SlipVelocity, LongVelocity);

		// How far the tire may be bent before it slides
		float longScale = Sign(SlipVelocity) / TireSpringLong;
		longScale *= SuspensionForce;
		float latScale = Sign(LatVelocity) / TireSpringLat;
		latScale *= SuspensionForce;
		float latMove = datTimeManager::GetSeconds() * LatVelocity;
		float longMove = datTimeManager::GetSeconds() * SlipVelocity;
		float friction = StaticFric * GroundFriction;
		float longFriction = friction;
		float longLimit = friction * longScale;
		float absSlipLat = fabsf(SlipLat);
		float absSlipLong = fabsf(SlipLong);
		float longFraction;
		if (absSlipLong > OptimumSlipPercent
			&& (longMove > 0.0f ? TireDispLong < longLimit && longLimit - TireDispLong >= longMove
				: TireDispLong > longLimit && longLimit - TireDispLong <= longMove)) {
			longFraction = 0.0f;
		} else {
			longFriction = ComputeFriction(SlipLong, &longFraction);
			longLimit = longFriction * longScale;
		}
		float latFriction = friction;
		float latLimit = friction * latScale;
		float latFraction;
		if (absSlipLat > OptimumSlipPercent
			&& (latMove > 0.0f ? TireDispLat < latLimit && latLimit - TireDispLat >= latMove
				: TireDispLat > latLimit && latLimit - TireDispLat <= latMove)) {
			latFraction = 0.0f;
		} else {
			latFriction = ComputeFriction(SlipLat, &latFraction);
			latLimit = latFriction * latScale;
		}

		// The direction that slips more sets the friction of both.
		float slip = absSlipLong;
		bool isLong = true;
		if (SlipLat > slip) {
			slip = SlipLat;
			isLong = false;
		} else if (-SlipLat > slip) {
			slip = -SlipLat;
			isLong = false;
		}
		if (slip >= OptimumSlipPercent) {
			float lowest = isLong ? longFriction : latFriction;
			if (latFriction > lowest)
				latLimit = latScale * lowest;
			if (longFriction > lowest)
				longLimit = longScale * lowest;
			longFriction = lowest;
		} else {
			longFriction = friction;
		}

		float relax = fabsf(wheelSpeed) * datTimeManager::GetSeconds() * TireRelaxRate;
		float longSlide = 0.0f;
		float latSlide = 0.0f;
		bool longSticking, latSticking;
		FUN_0056db00(&TireDispLong, longLimit, longMove, relax, &longSlide, &longSticking);
		FUN_0056db00(&TireDispLat, latLimit, latMove, relax, &latSlide, &latSticking);
		float latRate = latSlide * datTimeManager::GetInvSeconds();
		TireForceLat = -(TireDispLat * TireSpringLat) - latRate * TireDampLat;
		float longRate = longSlide * datTimeManager::GetInvSeconds();
		TireForceLong = -(TireSpringLong * TireDispLong) - longRate * TireDampLong;

		float force2 = TireForceLat * TireForceLat + TireForceLong * TireForceLong;
		float limit2 = longFriction * SuspensionForce;
		limit2 *= limit2;
		if (force2 > limit2) {
			if ((!longSticking && absSlipLong > OptimumSlipPercent) || (!latSticking && absSlipLat > OptimumSlipPercent)) {
				float scale = -sqrtf(limit2 / (SlipVelocity * SlipVelocity + LatVelocity * LatVelocity));
				TireForceLat = scale * LatVelocity;
				TireForceLong = scale * SlipVelocity;
			} else {
				float scale = sqrtf(limit2 / force2);
				TireForceLat *= scale;
				TireForceLong *= scale;
			}
		}

		if (!longSticking) {
			if (!latSticking)
				Slip = Max(latFraction, longFraction);
			else
				Slip = longFraction;
		} else if (!latSticking) {
			Slip = latFraction;
		} else {
			Slip = 0.0f;
		}
		Sliding = Slip > 0.5f;
		RollingTorque = Radius * TireForceLong;

		// The ground holds the tire back.
		float drag = GroundDrag * SuspensionForce;
		float latDrag = TireDragCoefLat * LatVelocity;
		latDrag *= drag;
		latDrag *= absLat;
		latDrag = -latDrag;
		float longDrag = drag * TireDragCoefLong;
		longDrag *= LongVelocity;
		longDrag *= absLong;
		longDrag = -longDrag;
		longDrag *= GroundDepth + 1.0f;
		Vector3 force;
		force.Scale(ContactMatrix.a, latDrag + TireForceLat);
		force.AddScaled(ContactMatrix.c, -TireForceLong - longDrag);
		Vector3 reaction;
		reaction.Negate(force);
		if (PHSIM->ApplyForce(Contact.Inst->GetLevelIndex(), reaction, Contact.Position, InertialCS->GetMass()))
			force.Negate(reaction);
		force.AddScaled(ContactMatrix.b, SuspensionForce);
		InertialCS->ApplyCenterForce(force, ContactMatrix.d);
		Vector3 torque;
		torque.Cross(offset, force);
		torque.Multiply(CarSim->Unknown48);
		InertialCS->AddTorque(torque);
	} else {
		OnGround = false;
		Slip = 0.0f;
		Sliding = false;
		TireDispLat = 0.0f;
		TireDispLong = 0.0f;
		RollingTorque = 0.0f;
		TireForceLong = 0.0f;
		TireForceLat = 0.0f;
	}

	if (CamberLimit > -1.0f && CamberLimit != 0.0f)
		CamberAngle = Sign(Center.x) * SuspensionDisp * CamberLimit;

	if (AxleLimit <= 0.0f) {
		Rotation = fmodf(AngVelocity * datTimeManager::GetSeconds() + Rotation, 2.0f * PI);
	} else {
		// On an axle it follows the ground.
		float angle = 0.0f;
		if (OnGround) {
			angle = -(asinf(ContactMatrix.c.y) - asinf(WheelMatrix.c.y));
			angle = Clamp(angle, -AxleLimit, AxleLimit);
		}
		Approach(Rotation, angle, 4.0f, datTimeManager::GetSeconds());
	}

	WheelMatrix.d.AddScaled(WheelMatrix.a, Clamp(TireDispLat, -TireDispLimitLat, TireDispLimitLat) * -0.1f);
	WheelMatrix.d.AddScaled(WheelMatrix.b, SuspensionDisp - GetVisualDispVert());
}
