// Not exact yet, from src/age/ph/constrainedics.cpp.
#include "ph/constrainedics.h"

// Differs in the operand order of three products in turn.Cross(dir) and the dot after it. 14 variants.
// 0x00597490
bool phConstrainedICS::CanPush(const phImpactContact &contact, bool isA, const Vector3 &push) const
{
	if (HasRotationLimit == 1) {
		if (RotationDOF == 2) {
			Vector3 dir;
			Matrix.Transform3x3(RotationDir, dir);
			if (acosf(dir.Dot(RotationDir)) > RotationLimit) {
				Vector3 axis;
				axis.Set(dir);
				axis.Cross(RotationDir);
				contact.GetPart(isA, dir);
				Vector3 turn(push);
				turn.Cross(dir);
				return axis.Dot(turn) < 0.0f ? 1 : 0;
			}
		} else if (RotationDOF == 1) {
			Quaternion orient;
			float angle = GetTurnedAngle(orient);
			if (angle > RotationLimit - 0.1f) {
				Vector3 normal;
				contact.GetPart(isA, normal);
				Vector3 turn;
				turn.Set(push);
				turn.Cross(normal);
				Quaternion turned;
				turned = Start;
				turned.Conjugate();
				turned.Multiply(orient);
				Vector3 axis;
				axis.Set(turned.x, turned.y, turned.z);
				Start.InverseTransform(turn);
				return !SameSign(turn.Dot(RotationDir), axis.Dot(RotationDir));
			}
		}
	}
	return true;
}

// Differs in the order of three dot products and in the stack use of the first AddScaled (30 of 198 instructions). 11 variants.
// 0x00597B30
void phConstrainedICS::ApplyRotationLimit()
{
	if (HasRotationLimit == 1) {
		if (RotationDOF == 2) {
			Vector3 dir;
			Matrix.Transform3x3(RotationDir, dir);
			float angle = acosf(dir.Dot(RotationDir));
			if (angle > RotationLimit) {
				Vector3 axis;
				axis.Set(dir);
				axis.Cross(RotationDir);
				axis.Normalize();
				Quaternion back;
				back.FromUnitAxisAngle(axis, angle - RotationLimit);
				Matrix34 matrix;
				matrix.FromQuaternion(back);
				Matrix.Dot3x3(matrix);
				float speed = -AngVelocity.Dot(axis);
				if (speed > 0.0f)
					AngVelocity.AddScaled(axis, (LimitElasticity + 1.0f) * speed);
			}
		} else if (RotationDOF == 1) {
			Quaternion orient;
			float angle = GetTurnedAngle(orient);
			if (angle > RotationLimit) {
				orient.MakeClosest(Start);
				orient.Slerp((angle - RotationLimit) / angle, orient, Start);
				Matrix.FromQuaternion(orient);
				Quaternion turned;
				turned = Start;
				turned.Conjugate();
				turned.Multiply(orient);
				Vector3 axis;
				axis.Set(turned.x, turned.y, turned.z);
				axis.Normalize();
				Vector3 turn;
				Start.InverseTransform(AngVelocity, turn);
				float speed = axis.Dot(turn);
				if (speed > 0.0f)
					AngVelocity.AddScaled(axis, -((LimitElasticity + 1.0f) * speed));
			}
		}
	}
}

// 10 variants. Differs only in the operand order of the products of torque.Cross(AngMomentum, AngVelocity) (18 instructions), as in the base class. Not tried: torque.Set(AngMomentum) and Cross(AngVelocity).
// 0x00597700
void phConstrainedICS::GetLocalAcceleration(const Vector3 &position, Vector3 &acceleration)
{
	Vector3 offset;
	offset.Subtract(position, Matrix.d);
	acceleration.Cross(AngVelocity, offset);
	acceleration.Cross(AngVelocity, acceleration);	// sic, y and z are made from the new x
	if (TranslationDOF > 0) {
		Vector3 linear(Force);
		linear.Scale(InvMass);
		if (TranslationDOF == 1)
			linear.Scale(TranslationDir, linear.Dot(TranslationDir));
		else if (TranslationDOF == 2)
			linear.SubtractScaled(TranslationDir, linear.Dot(TranslationDir));
		acceleration.Add(linear);
	}
	Vector3 torque, turn;
	if (RotationDOF == 1) {
		torque.Set(Torque);
		float x = torque.Dot(Matrix.a) * InvAngInertia.x;
		float y = torque.Dot(Matrix.b) * InvAngInertia.y;
		float z = torque.Dot(Matrix.c) * InvAngInertia.z;
		turn.Scale(Matrix.a, x);
		turn.AddScaled(Matrix.b, y);
		turn.AddScaled(Matrix.c, z);
		turn.Scale(RotationDir, turn.Dot(RotationDir));
		turn.Cross(offset);
		acceleration.Add(turn);
	} else if (RotationDOF == 3) {
		torque.Cross(AngMomentum, AngVelocity);
		torque.Add(Torque);
		float x = torque.Dot(Matrix.a) * InvAngInertia.x;
		float y = torque.Dot(Matrix.b) * InvAngInertia.y;
		float z = torque.Dot(Matrix.c) * InvAngInertia.z;
		turn.Scale(Matrix.a, x);
		turn.AddScaled(Matrix.b, y);
		turn.AddScaled(Matrix.c, z);
		turn.Cross(offset);
		acceleration.Add(turn);
	}
}

// 6 versions (9 compiles). The same 446 instructions; what differs is the size of the frame (retail has 4 more bytes of locals, as in the base
// class), the slot of velocity.y before impulse is added, and the order of the three products in the last Dot3x3 (retail y, z, x).
// Tried without luck: a vector of its own for the scaled angChange, and for the sum with impulse.
// The same as in the base class, but the changes of the velocities go through the directions that are held.
// 0x00596BF0
void phConstrainedICS::UpdateContacts(float seconds)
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
	if (TranslationDOF > 0) {
		if (TranslationDOF == 1) {
			Velocity.AddScaled(TranslationDir, velocity.Dot(TranslationDir));
		} else if (TranslationDOF == 2) {
			Vector3 held;
			held.SubtractScaled(velocity, TranslationDir, velocity.Dot(TranslationDir));
			Velocity.Add(held);
		} else {
			Velocity.Add(velocity);
		}
		Momentum.Scale(Velocity, Mass);
	}
	if (RotationDOF > 0) {
		if (RotationDOF == 1) {
			AngVelocity.AddScaled(RotationDir, angChange.Dot(RotationDir));
		} else if (RotationDOF == 2) {
			Vector3 held;
			held.SubtractScaled(angChange, RotationDir, angChange.Dot(RotationDir));
			AngVelocity.Add(held);
		} else {
			AngVelocity.Add(angChange);
		}
		AngMomentum.Dot3x3(AngVelocity, inertia);
	}
}

// 10 compiles. 16 of 513 lines differ, all the order of two operands: the first product of matrix.a.Scale (retail loads offset.z and offset.y
// first) and matrix.b.y and matrix.c.z += InvMass at the end (retail loads InvMass first, but not for a.x). Number and place of the locals,
// Vector3 for the nine products (worse), and ways to copy a matrix made no difference.
static inline float Square(float x) { return x * x; }	// our name

// 0x00597DE0
void phConstrainedICS::GetInvMassMatrix(const phImpactContact &contact, Matrix34 &matrix, bool isA) const
{
	if (RotationDOF >= 1) {
		Vector3 offset;
		if (isA)
			offset.Set(contact.PositionA);
		else
			offset.Set(contact.PositionB);
		offset.Subtract(Matrix.d);
		if (CanPush(contact, isA, offset)) {
			if (RotationDOF == 1) {
				// The turn that an impulse of 1 on each axis gives, around the only direction.
				matrix.a.Cross(RotationDir, offset);
				matrix.b.Set(matrix.a);
				matrix.c.Set(matrix.a);
				Matrix34 inertia;
				GetInverseInertiaMatrix(inertia);
				matrix.a.Scale(RotationDir.x * (offset.z * inertia.b.x - offset.y * inertia.c.x)
					+ RotationDir.y * (inertia.b.y * offset.z - inertia.c.y * offset.y)
					+ RotationDir.z * (inertia.b.z * offset.z - inertia.c.z * offset.y));
				matrix.b.Scale(RotationDir.x * (offset.x * inertia.c.x - inertia.a.x * offset.z)
					+ RotationDir.y * (offset.x * inertia.c.y - inertia.a.y * offset.z)
					+ RotationDir.z * (offset.x * inertia.c.z - inertia.a.z * offset.z));
				matrix.c.Scale(RotationDir.x * (inertia.a.x * offset.y - offset.x * inertia.b.x)
					+ RotationDir.y * (inertia.a.y * offset.y - offset.x * inertia.b.y)
					+ RotationDir.z * (inertia.a.z * offset.y - offset.x * inertia.b.z));
			} else if (RotationDOF == 2) {
				Matrix34 inertia;
				GetInverseInertiaMatrix(inertia);
				Vector3 dot;	// of the turn on each axis with the direction
				float xz = inertia.b.z * offset.z - inertia.c.z * offset.y;
				float xy = inertia.b.y * offset.z - inertia.c.y * offset.y;
				float xx = inertia.b.x * offset.z - inertia.c.x * offset.y;
				dot.x = xx * RotationDir.x + xy * RotationDir.y + xz * RotationDir.z;
				float yz = inertia.c.z * offset.x - inertia.a.z * offset.z;
				float yy = inertia.c.y * offset.x - inertia.a.y * offset.z;
				float yx = inertia.c.x * offset.x - inertia.a.x * offset.z;
				dot.y = yx * RotationDir.x + yy * RotationDir.y + yz * RotationDir.z;
				float zz = inertia.a.z * offset.y - inertia.b.z * offset.x;
				float zy = inertia.a.y * offset.y - inertia.b.y * offset.x;
				float zx = inertia.a.x * offset.y - inertia.b.x * offset.x;
				dot.z = zx * RotationDir.x + zy * RotationDir.y + zz * RotationDir.z;
				matrix.a.x = (xy - dot.x * RotationDir.y) * offset.z - (xz - dot.x * RotationDir.z) * offset.y;
				matrix.a.y = (xz - dot.x * RotationDir.z) * offset.x - (xx - dot.x * RotationDir.x) * offset.z;
				matrix.a.z = (xx - dot.x * RotationDir.x) * offset.y - (xy - dot.x * RotationDir.y) * offset.x;
				matrix.b.x = (yy - dot.y * RotationDir.y) * offset.z - (yz - dot.y * RotationDir.z) * offset.y;
				matrix.b.y = (yz - dot.y * RotationDir.z) * offset.x - (yx - dot.y * RotationDir.x) * offset.z;
				matrix.b.z = (yx - dot.y * RotationDir.x) * offset.y - (yy - dot.y * RotationDir.y) * offset.x;
				matrix.c.x = (zy - dot.z * RotationDir.y) * offset.z - (zz - dot.z * RotationDir.z) * offset.y;
				matrix.c.y = (zz - dot.z * RotationDir.z) * offset.x - (zx - dot.z * RotationDir.x) * offset.z;
				matrix.c.z = (zx - dot.z * RotationDir.x) * offset.y - (zy - dot.z * RotationDir.y) * offset.x;
			} else if (RotationDOF == 3) {
				Matrix34 turned(Matrix);
				turned.Dot3x3CrossProdMtx(offset);
				Matrix34 scaled;
				scaled.a.Scale(turned.a, InvAngInertia.x);
				scaled.b.Scale(turned.b, InvAngInertia.y);
				scaled.c.Scale(turned.c, InvAngInertia.z);
				turned.Transpose();
				matrix.Dot3x3(turned, scaled);
			}
		} else {
			matrix.Zero3x3();
		}
	} else {
		matrix.Zero3x3();
	}
	if (TranslationDOF == 1) {
		matrix.a.x += Square(TranslationDir.x) * InvMass;
		matrix.b.y += Square(TranslationDir.y) * InvMass;
		matrix.c.z += Square(TranslationDir.z) * InvMass;
		float xy = TranslationDir.x * TranslationDir.y * InvMass;
		matrix.a.y += xy;
		matrix.b.x += xy;
		float xz = TranslationDir.x * TranslationDir.z * InvMass;
		matrix.a.z += xz;
		matrix.c.x += xz;
		float yz = TranslationDir.y * TranslationDir.z * InvMass;
		matrix.b.z += yz;
		matrix.c.y += yz;
	} else if (TranslationDOF == 2) {
		matrix.a.x += (1.0f - Square(TranslationDir.x)) * InvMass;
		matrix.b.y += (1.0f - Square(TranslationDir.y)) * InvMass;
		matrix.c.z += (1.0f - Square(TranslationDir.z)) * InvMass;
		float xy = TranslationDir.x * TranslationDir.y * InvMass;
		matrix.a.y -= xy;
		matrix.b.x -= xy;
		float xz = TranslationDir.x * TranslationDir.z * InvMass;
		matrix.a.z -= xz;
		matrix.c.x -= xz;
		float yz = TranslationDir.y * TranslationDir.z * InvMass;
		matrix.b.z -= yz;
		matrix.c.y -= yz;
	} else if (TranslationDOF == 3) {
		matrix.a.x += InvMass;
		matrix.b.y += InvMass;
		matrix.c.z += InvMass;
	}
	matrix.d.Zero();
}

// 10 compiles. The size is right and everything up to the last part is the same; there retail loads InvMass last in every product and sum, here it
// is loaded first (56 of 533 lines). Square() is above.
// 0x005984E0
void phConstrainedICS::GetInvMassMatrix(const phImpactContact &contact, const Vector3 &pushPosition, Matrix34 &matrix, bool isA) const
{
	if (RotationDOF >= 1) {
		Vector3 offset;
		if (isA)
			offset.Set(contact.PositionA);
		else
			offset.Set(contact.PositionB);
		offset.Subtract(Matrix.d);
		if (CanPush(contact, isA, offset)) {
			Vector3 pushOffset(pushPosition);
			pushOffset.Subtract(Matrix.d);
			if (RotationDOF == 1) {
				// The turn that an impulse of 1 on each axis gives, around the only direction.
				matrix.a.Cross(RotationDir, pushOffset);
				matrix.b.Set(matrix.a);
				matrix.c.Set(matrix.a);
				Matrix34 inertia;
				GetInverseInertiaMatrix(inertia);
				matrix.a.Scale(RotationDir.x * (offset.z * inertia.b.x - offset.y * inertia.c.x)
					+ RotationDir.y * (inertia.b.y * offset.z - inertia.c.y * offset.y)
					+ RotationDir.z * (inertia.b.z * offset.z - inertia.c.z * offset.y));
				matrix.b.Scale(RotationDir.x * (offset.x * inertia.c.x - inertia.a.x * offset.z)
					+ RotationDir.y * (offset.x * inertia.c.y - inertia.a.y * offset.z)
					+ RotationDir.z * (offset.x * inertia.c.z - inertia.a.z * offset.z));
				matrix.c.Scale(RotationDir.x * (inertia.a.x * offset.y - offset.x * inertia.b.x)
					+ RotationDir.y * (inertia.a.y * offset.y - offset.x * inertia.b.y)
					+ RotationDir.z * (inertia.a.z * offset.y - offset.x * inertia.b.z));
			} else if (RotationDOF == 2) {
				Matrix34 inertia;
				GetInverseInertiaMatrix(inertia);
				Vector3 dot;	// of the turn on each axis with the direction
				float xz = inertia.b.z * offset.z - inertia.c.z * offset.y;
				float xy = inertia.b.y * offset.z - inertia.c.y * offset.y;
				float xx = inertia.b.x * offset.z - inertia.c.x * offset.y;
				dot.x = xx * RotationDir.x + xy * RotationDir.y + xz * RotationDir.z;
				float yz = inertia.c.z * offset.x - inertia.a.z * offset.z;
				float yy = inertia.c.y * offset.x - inertia.a.y * offset.z;
				float yx = inertia.c.x * offset.x - inertia.a.x * offset.z;
				dot.y = yx * RotationDir.x + yy * RotationDir.y + yz * RotationDir.z;
				float zz = inertia.a.z * offset.y - inertia.b.z * offset.x;
				float zy = inertia.a.y * offset.y - inertia.b.y * offset.x;
				float zx = inertia.a.x * offset.y - inertia.b.x * offset.x;
				dot.z = zx * RotationDir.x + zy * RotationDir.y + zz * RotationDir.z;
				matrix.a.x = (xy - dot.x * RotationDir.y) * pushOffset.z - (xz - dot.x * RotationDir.z) * pushOffset.y;
				matrix.a.y = (xz - dot.x * RotationDir.z) * pushOffset.x - (xx - dot.x * RotationDir.x) * pushOffset.z;
				matrix.a.z = (xx - dot.x * RotationDir.x) * pushOffset.y - (xy - dot.x * RotationDir.y) * pushOffset.x;
				matrix.b.x = (yy - dot.y * RotationDir.y) * pushOffset.z - (yz - dot.y * RotationDir.z) * pushOffset.y;
				matrix.b.y = (yz - dot.y * RotationDir.z) * pushOffset.x - (yx - dot.y * RotationDir.x) * pushOffset.z;
				matrix.b.z = (yx - dot.y * RotationDir.x) * pushOffset.y - (yy - dot.y * RotationDir.y) * pushOffset.x;
				matrix.c.x = (zy - dot.z * RotationDir.y) * pushOffset.z - (zz - dot.z * RotationDir.z) * pushOffset.y;
				matrix.c.y = (zz - dot.z * RotationDir.z) * pushOffset.x - (zx - dot.z * RotationDir.x) * pushOffset.z;
				matrix.c.z = (zx - dot.z * RotationDir.x) * pushOffset.y - (zy - dot.z * RotationDir.y) * pushOffset.x;
			} else if (RotationDOF == 3) {
				Matrix34 turned(Matrix);
				turned.Dot3x3CrossProdMtx(pushOffset);
				Matrix34 scaled;
				scaled.a.Scale(turned.a, InvAngInertia.x);
				scaled.b.Scale(turned.b, InvAngInertia.y);
				scaled.c.Scale(turned.c, InvAngInertia.z);
				turned.Set(Matrix);
				turned.Dot3x3CrossProdMtx(offset);
				turned.Transpose();
				matrix.Dot3x3(turned, scaled);
			}
		} else {
			matrix.Zero3x3();
		}
	} else {
		matrix.Zero3x3();
	}
	if (TranslationDOF == 1) {
		matrix.a.x += Square(TranslationDir.x) * InvMass;
		matrix.b.y += Square(TranslationDir.y) * InvMass;
		matrix.c.z += Square(TranslationDir.z) * InvMass;
		float xy = TranslationDir.x * TranslationDir.y * InvMass;
		matrix.a.y += xy;
		matrix.b.x += xy;
		float xz = TranslationDir.x * TranslationDir.z * InvMass;
		matrix.a.z += xz;
		matrix.c.x += xz;
		float yz = TranslationDir.y * TranslationDir.z * InvMass;
		matrix.b.z += yz;
		matrix.c.y += yz;
	} else if (TranslationDOF == 2) {
		matrix.a.x += (1.0f - Square(TranslationDir.x)) * InvMass;
		matrix.b.y += (1.0f - Square(TranslationDir.y)) * InvMass;
		matrix.c.z += (1.0f - Square(TranslationDir.z)) * InvMass;
		float xy = TranslationDir.x * TranslationDir.y * InvMass;
		matrix.a.y -= xy;
		matrix.b.x -= xy;
		float xz = TranslationDir.x * TranslationDir.z * InvMass;
		matrix.a.z -= xz;
		matrix.c.x -= xz;
		float yz = TranslationDir.y * TranslationDir.z * InvMass;
		matrix.b.z -= yz;
		matrix.c.y -= yz;
	} else if (TranslationDOF == 3) {
		matrix.a.x += InvMass;
		matrix.b.y += InvMass;
		matrix.c.z += InvMass;
	}
	matrix.d.Zero();
}

// 10 compiles. 16 of 663 lines differ: the two operands of four x terms (Force.Dot, Momentum.Add(Impulse), Matrix.b.Dot, Matrix.d.Add) are the other
// way round, which changes with the vectors around them. Clamp() is the inline function of inertia.cpp.
// 0x00598C30
void phConstrainedICS::UpdateSample(float seconds)
{
	if (UsesGradients) {
		UpdateContacts(seconds);
	} else {
		if (TranslationDOF == 1) {
			Momentum.AddScaled(TranslationDir, Impulse.Dot(TranslationDir));
			Momentum.AddScaled(TranslationDir, TranslationDir.Dot(Force) * seconds);
		} else if (TranslationDOF == 2) {
			Vector3 push(Impulse);
			push.SubtractScaled(TranslationDir, Impulse.Dot(TranslationDir));
			Momentum.Add(push);
			push.Set(Force);
			push.SubtractScaled(TranslationDir, TranslationDir.Dot(Force));
			push.Scale(seconds);
			Momentum.Add(push);
		} else if (TranslationDOF == 3) {
			Momentum.Add(Impulse);
			Momentum.AddScaled(Force, seconds);
		}
		if (TranslationDOF > 0)
			Velocity.Scale(Momentum, InvMass);

		if (RotationDOF > 0) {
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
			if (RotationDOF == 1)
				AngVelocity.Scale(RotationDir, AngVelocity.Dot(RotationDir));
			else if (RotationDOF == 2)
				AngVelocity.SubtractScaled(RotationDir, RotationDir.Dot(AngVelocity));
		}
	}

	if (TranslationDOF > 0) {
		float speed2 = Velocity.Mag2();
		if (speed2 > MaxSpeed * MaxSpeed) {
			float scale = (speed2 != 0.0f ? 1.0f / sqrtf(speed2) : 0.0f) * MaxSpeed;
			Velocity.Scale(scale);
			Momentum.Scale(scale);
		}
		if (TranslationDOF == 1) {
			Matrix.d.AddScaled(TranslationDir, LastPush.Dot(TranslationDir));
		} else if (TranslationDOF == 2) {
			Vector3 push(LastPush);
			push.SubtractScaled(TranslationDir, LastPush.Dot(TranslationDir));
			Matrix.d.Add(push);
		} else if (TranslationDOF == 3) {
			Matrix.d.Add(LastPush);
		}
		Matrix.d.AddScaled(Velocity, seconds);
	}

	if (RotationDOF > 0) {
		if (RotationDOF == 1) {
			LastTurn.Scale(RotationDir, LastTurn.Dot(RotationDir));
		} else if (RotationDOF == 2) {
			Vector3 turn(LastTurn);
			turn.SubtractScaled(RotationDir, LastTurn.Dot(RotationDir));
			LastTurn.Set(turn);
		}
		LastTurn.AddScaled(AngVelocity, seconds);
		float turn2 = LastTurn.Mag2();
		if (turn2 > 1e-15f) {
			float turn = sqrtf(turn2);
			LastTurn.Scale(1.0f / turn);
			Matrix.RotateUnitAxis(LastTurn, turn);
			ApplyRotationLimit();
		}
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
