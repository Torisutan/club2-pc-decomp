// Close, not exact. Belongs in src/age/vehicle/wheel.c.
#include "vehicle/wheel.h"
#include "vehicle/carsim.h"
#include "data/timemgr.h"
#include "ph/material.h"
#include "vector/mathutil.h"

// For phLevel a header of its own (ph/level.h) once ComputeDwtdw is exact.
class phCollider;
class phIntersection;
class phMaterial;

// The class name is from the exe, the member names are ours. The placeholders keep GetMaterial in its place.
class phLevel {
public:
	virtual ~phLevel();
	virtual void Virtual04(); virtual void Virtual08(); virtual void Virtual0C(); virtual void Virtual10();
	virtual void Virtual14(); virtual void Virtual18(); virtual void Virtual1C(); virtual void Virtual20();
	virtual void Virtual24(); virtual void Virtual28(); virtual void Virtual2C(); virtual void Virtual30();
	virtual void Virtual34(); virtual void Virtual38(); virtual void Virtual3C(); virtual void Virtual40();
	virtual void Virtual44(); virtual void Virtual48(); virtual void Virtual4C(); virtual void Virtual50();
	virtual void Virtual54(); virtual void Virtual58(); virtual void Virtual5C(); virtual void Virtual60();
	virtual void Virtual64(); virtual void Virtual68(); virtual void Virtual6C(); virtual void Virtual70();
	virtual void Virtual74(); virtual void Virtual78(); virtual void Virtual7C(); virtual void Virtual80();
	virtual void Virtual84(); virtual void Virtual88(); virtual void Virtual8C(); virtual void Virtual90();
	virtual void Virtual94(); virtual void Virtual98(); virtual void Virtual9C(); virtual void VirtualA0();
	virtual void VirtualA4(); virtual void VirtualA8(); virtual void VirtualAC(); virtual void VirtualB0();
	virtual void VirtualB4(); virtual void VirtualB8(); virtual void VirtualBC();
	virtual const phMaterial *GetMaterial(const phIntersection &intersection);

	phCollider *GetCollider(int index);

	static phLevel *GetInstance() { return Instance; }

private:
	static phLevel *Instance;
};

float vehWheel::WeatherFriction = 1.0f;

// Our names.
static float MinNormalY = 0.17f; // on steeper ground the tires have no grip
static float BumpSpeedPower = 0.25f;
static float TireRelaxRate = 0.1f;
extern const lvlMaterial *DefaultMaterial;

// Our names. These two are set elsewhere.
extern bool SuspensionPush; // 0x006C5210
extern bool SuspensionStop; // 0x006C5211

// 5 instructions: retail stores distance in its stack slot, ours keeps it in a register until the return. Tried: other names
// and groupings for the sum, Min() or ?: for the limit, doubles, reuse of the parameters, permute.py.
// The suspension displacement for an intersection at this distance along the probe.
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
// -SuspensionExtent out each time is needed (a local for it is spilled). Tried: every operand order, locals, inline helpers, doubles.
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

// About 230 of 820 instructions. Everything up to the call of CalcSuspensionForce is right but for the code after GetCollider
// (retail keeps the three ground velocities in FPU registers), the first dot product, one product and one sum. After it, retail
// places the branch for small speeds before the calculation of maxSlope, and inlines Clamp; with ours Clamp is a call.
// With a bool instead of the || Clamp is inlined but the test for it is not folded. All values and branches were read from retail.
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
		phCollider *collider = phLevel::GetInstance()->GetCollider(Contact.Inst->LevelIndex);
		if (collider) {
			Vector3 groundVelocity;
			if (collider->InertialCS) {
				Vector3 v;
				collider->InertialCS->GetLocalVelocity(Contact.Position, v, Contact.Part);
				groundVelocity.Set(v.x, v.y, v.z);
			} else {
				groundVelocity.Set(0.0f, 0.0f, 0.0f);
			}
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

		const phMaterial *material = phLevel::GetInstance()->GetMaterial(Contact);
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
		float maxSlope;
		if (speed < 0.0000001f || gripSlope <= (maxSlope = ((1.0f / OptimumSlipPercent) / speed) * SuspensionForce * friction * Radius * Radius)) {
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
			gripSlope = maxSlope;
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
			*slope = gripSlope;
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
