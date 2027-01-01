
// Not exact yet, from src/age/ph/inertia.cpp.
#include "ph/collider.h"
#include "ph/impact.h"
#include "ph/mathinertia.h"
#include "data/timemgr.h"

// phInertialCS::UpdateSample: only isClamped is set to 0 in another place (4 of 425 instructions). 12 variants.
// Round 9 (2 more): a reference to MaxAngSpeed 12 lines, the 0 as a statement of its own still 4.
// 0x00596470
void phInertialCS::UpdateSample(float seconds)
{
	if (UsesGradients) {
		UpdateContacts(seconds);
	} else {
		Momentum.Add(Impulse);
		Momentum.AddScaled(Force, seconds);
		Velocity.Scale(Momentum, InvMass);

		AngMomentum.Add(AngImpulse);
		AngMomentum.AddScaled(Torque, seconds);
		// The angular velocity around the axes of the object.
		float x = AngMomentum.Dot(Matrix.a) * InvAngInertia.x;
		float y = Matrix.b.Dot(AngMomentum) * InvAngInertia.y;
		float z = Matrix.c.Dot(AngMomentum) * InvAngInertia.z;
		int isClamped = 0;
		x = Clamp(x, -MaxAngSpeed.x, MaxAngSpeed.x, &isClamped);
		y = Clamp(y, -MaxAngSpeed.y, MaxAngSpeed.y, &isClamped);
		z = Clamp(z, -MaxAngSpeed.z, MaxAngSpeed.z, &isClamped);
		if (isClamped) {
			AngMomentum.Scale(Matrix.a, x * AngInertia.x);
			AngMomentum.AddScaled(Matrix.b, y * AngInertia.y);
			AngMomentum.AddScaled(Matrix.c, z * AngInertia.z);
		}
		AngVelocity.Scale(Matrix.a, x);
		AngVelocity.AddScaled(Matrix.b, y);
		AngVelocity.AddScaled(Matrix.c, z);
	}

	float speed2 = Velocity.Mag2();
	if (speed2 > MaxSpeed * MaxSpeed) {
		float scale = (speed2 != 0.0f ? 1.0f / sqrtf(speed2) : 0.0f) * MaxSpeed;
		Velocity.Scale(scale);
		Momentum.Scale(scale);
	}
	Matrix.d.AddScaled(Velocity, seconds);
	Matrix.d.Add(LastPush, Matrix.d);

	LastTurn.AddScaled(AngVelocity, seconds);
	float turn2 = LastTurn.Mag2();
	if (turn2 > 1e-15f) {
		float turn = sqrtf(turn2);
		LastTurn.Scale(1.0f / turn);
		Matrix.RotateUnitAxis(LastTurn, turn);
	}

	Force.Zero();
	Torque.Zero();
	Impulse.Zero();
	AngImpulse.Zero();
	FramePush.Add(LastPush);
	LastPush.Zero();
	LastTurn.Zero();
	UsesGradients = 0;
	ForceGradient.Zero();
	TorqueGradient.Zero();
	AngTorqueGradient.Zero();
	NumUpdates++;
	if (NumUpdates > 512)
		FixMatrix();
}

// phInertialCS::GetLocalAcceleration: the operands of some products are the other way round, and the last cross product. 10
// variants.
// Round 8: DotProduct for ax and w in the second cross product leave 12 lines.
// Round 9: 5 variants: none below 12 lines.
// Round 9, second try (5 more): AngVelocity in place of w, AngMomentum % w, components in Set: 8 lines at best, each form turns other products.
// 0x00595C40
void phInertialCS::GetLocalAcceleration(const Vector3 &position, Vector3 &acceleration)
{
	Vector3 offset;
	offset.Subtract(position, Matrix.d);
	const Vector3 &w = AngVelocity;
	acceleration.Cross(w, offset);
	float y = w.z * acceleration.x - w.x * acceleration.z;
	float z = w.x * acceleration.y - w.y * acceleration.x;
	acceleration.x = w.y * acceleration.z - w.z * acceleration.y;
	acceleration.y = y;
	acceleration.z = z;
	acceleration.AddScaled(Force, InvMass);

	Vector3 torque;
	torque.Cross(AngMomentum, w);
	torque.Add(Torque);
	float ax = torque.DotProduct(Matrix.a) * InvAngInertia.x;
	float ay = torque.Dot(Matrix.b) * InvAngInertia.y;
	float az = torque.Dot(Matrix.c) * InvAngInertia.z;
	Vector3 turn;
	turn.Scale(Matrix.a, ax);
	turn.AddScaled(Matrix.b, ay);
	turn.AddScaled(Matrix.c, az);
	turn.Cross(offset);
	acceleration.Add(turn);
}
