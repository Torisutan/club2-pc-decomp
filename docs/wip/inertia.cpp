// Not exact yet, from src/age/ph/inertia.cpp.
#include "ph/inertia.h"

// phInertialCS::UpdateContacts: 6 of 342 instructions differ. Retail has 4 more bytes of locals and loads velocity.y before
// impulse.y once. 14 variants.
// Solves for the velocity at the end of the sample, as the contact forces depend on it.
// 0x00595F40
void phInertialCS::UpdateContacts(float seconds)
{
	float invMassSeconds = seconds * InvMass;
	Matrix34 velocityMatrix(ForceGradient);
	velocityMatrix.Scale(invMassSeconds);
	velocityMatrix.a.x += 1.0f;
	velocityMatrix.b.y += 1.0f;
	velocityMatrix.c.z += 1.0f;
	velocityMatrix.Inverse();

	Matrix34 turnMatrix(TorqueGradient);
	turnMatrix.Dot3x3(velocityMatrix);
	turnMatrix.Dot3x3Transpose(TorqueGradient);
	turnMatrix.Scale(-invMassSeconds * seconds);
	turnMatrix.AddScaled(AngTorqueGradient, seconds);
	Matrix34 inertia;
	GetInertiaMatrix(inertia);
	turnMatrix.FUN_00606470(inertia);

	Vector3 impulse(Impulse);
	impulse.AddScaled(Force, seconds);
	Vector3 scaled;
	scaled.Scale(impulse, -invMassSeconds);
	Vector3 change;
	change.Dot3x3(scaled, velocityMatrix);
	Vector3 angImpulse;
	angImpulse.Dot3x3Transpose(change, TorqueGradient);
	angImpulse.Add(AngImpulse);
	angImpulse.AddScaled(Torque, seconds);
	Vector3 angChange;
	angChange = turnMatrix.SolveSVD(angImpulse);

	Vector3 velocity;
	velocity.Scale(angChange, seconds);
	velocity.Dot3x3(TorqueGradient);
	velocity.Add(impulse);
	velocity.Scale(InvMass);
	velocity.Dot3x3(velocityMatrix);
	Velocity.Add(velocity);
	Momentum.Scale(Velocity, Mass);
	AngVelocity.Add(angChange);
	AngMomentum.Dot3x3(AngVelocity, inertia);
}

// phInertialCS::UpdateSample: only isClamped is set to 0 in another place (4 of 425 instructions). 12 variants.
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
	torque.Cross(AngMomentum, AngVelocity);
	torque.Add(Torque);
	float ax = torque.Dot(Matrix.a) * InvAngInertia.x;
	float ay = torque.Dot(Matrix.b) * InvAngInertia.y;
	float az = torque.Dot(Matrix.c) * InvAngInertia.z;
	Vector3 turn;
	turn.Scale(Matrix.a, ax);
	turn.AddScaled(Matrix.b, ay);
	turn.AddScaled(Matrix.c, az);
	turn.Cross(offset);
	acceleration.Add(turn);
}

// phInertialCS::GetStoppingImpulse: only the order of the three products of change.x. 10 variants.
// 0x00595800
float phInertialCS::GetStoppingImpulse(const Vector3 &normal, float speed, const Vector3 &position)
{
	if (speed >= 0.0f)
		return 0.0f;
	Matrix34 matrix;
	GetInvMassMatrix(position, matrix, true);
	Vector3 change;
	change.Dot3x3(normal, matrix);
	return speed * (-1.0f / change.Dot(normal));
}
