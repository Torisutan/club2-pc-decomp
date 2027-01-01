// Not exact: functions of src/age/vehicle/trailerjoint.c. Names and credits as there.

#include "vehicle/trailerjoint.h"
#include "vector/mathutil.h"
#include "data/timemgr.h"
#include "vector/transformpoint.h"

// As in the source file.
static inline void MakeCrossProduct(Matrix34 &matrix, const Vector3 &v)
{
	matrix.a.Set(0.0f, -v.z, v.y);
	matrix.b.Set(v.z, 0.0f, -v.x);
	matrix.c.Set(-v.y, v.x, 0.0f);
}

// 0x005715A0: the same steps; the terms of two sums come in another order, and retail keeps two or three
// more copies on the FPU stack in `mass` and before atan2f.
// Round 8 (12 variants): TransformVector for direction and mass in one expression leave 48 lines; frame right, 464 of 468 instructions.
// First difference: in y and z of direction retail adds z, x, y, ours x, z, y. Cross, operands of the dot products, an inline
// function for mass and no locals for the distances change nothing or are worse. Limit reached.
// 0x005715A0
void dgTrailerJoint::DoJointTorque(const Matrix34 &matrix1, const Matrix34 &transpose1, const Matrix34 &matrix2,
	const Matrix34 &transpose2, float &lean, float &leanVelocity, Vector3 &leanAxis, float &roll, float &rollVelocity)
{
	Vector3 axis;
	axis.Zero();

	// Where the second one points, seen from the first one.
	Vector3 direction;
	TransformVector(direction, matrix2.c, transpose1);
	Vector3 torque;
	torque.Zero();
	if (fabsf(direction.z) < cosf(FreeLean)) {
		if (direction.z >= 1.0f)
			lean = 0.0f;
		else if (direction.z <= -1.0f)
			lean = PI;
		else
			lean = acosf(direction.z);
		if (lean > 0.00001f) {
			axis.Set(direction.y, -direction.x, 0.0f);
			axis.Normalize();
		} else
			axis.Set(1.0f, 0.0f, 0.0f);
		leanAxis.Dot3x3(axis, matrix1);

		Vector3 velocity;
		velocity.Subtract(ICS2->AngVelocity, ICS1->AngVelocity);
		leanVelocity = -velocity.Dot(leanAxis);
		rollVelocity = -velocity.Dot(matrix2.c);
		Vector3 leaning = velocity + matrix2.c * rollVelocity;

		float distance1 = Offset1.Mag();
		float distance2 = Offset2.Mag();
		float mass = (distance1 > 0.0f ? distance1 : 1.0f) * (distance2 > 0.0f ? distance2 : 1.0f) / (ICS1->InvMass * distance2 + ICS2->InvMass * distance1);
		float spring = 40.0f / PI * mass;
		float damping = 10.0f * mass;
		Vector3 along;
		if (leaning.Mag2() > 1e-12f) {
			along.Set(leaning);
			along.Normalize();
		} else
			along.Zero();
		torque = leanAxis * (LeanFriction1 * lean * spring) - along * (damping * LeanFriction2);
	}

	if (fabsf(roll) > FreeRoll && (RollFriction1 != 0.0f || RollFriction2 != 0.0f || RollFriction3 != 0.0f)) {
		Vector3 local;
		local.Dot3x3(leanAxis, transpose2);
		Vector3 side = direction % axis;
		roll = atan2f(local.Dot(side), local.Dot(axis));
		float inertia = 1.0f / (ICS2->InvAngInertia.z + ICS1->InvAngInertia.z);
		float spring = 40.0f / PI * inertia;
		float damping = Unknown006C521C * inertia;
		float friction = 10.0f * inertia;
		float sign = rollVelocity > 0.00001f ? 1.0f : rollVelocity < -0.00001f ? -1.0f : 0.0f;
		torque += matrix2.c * (damping * rollVelocity * RollFriction3 + sign * friction * RollFriction2 + spring * roll * RollFriction1);
	}
	ICS1->AddTorque(-torque);
	ICS2->AddTorque(torque);
}

// 0x00571BB0: the same steps; the first Scale of `torque` is stored a little earlier in retail, and the terms
// of velocity1 and velocity2 are added in another order.
// Round 8 (6 variants: operator*, torque scaled first, Set and Scale, other order of the velocities, two torques, Transform3x3; also
// TransformVector): none is better than 36 lines. Frame right; first difference: the stores of angImpulse1.
// 0x00571BB0
void dgTrailerJoint::DoJointLimits(float lean, const Vector3 &leanAxis, float roll, const Vector3 &rollAxis, Vector3 &force,
	const Matrix34 &massMatrix, const Matrix34 &invInertia1, const Matrix34 &invInertia2, const Matrix34 &arm1, const Matrix34 &arm2)
{
	Matrix34 response, product, turn, transposed;
	response.d.Zero();
	product.d.Zero();
	response.Dot3x3(invInertia1, arm1);
	product.Dot3x3(invInertia2, arm2);
	response.a.Add(product.a);
	response.b.Add(product.b);
	response.c.Add(product.c);
	product.Dot3x3(response, massMatrix);
	turn.Set3x3(response);
	transposed.Transpose(response);
	response.Dot3x3Transpose(product, transposed);
	response.a.Add(invInertia1.a);
	response.a.Add(invInertia2.a);
	response.b.Add(invInertia1.b);
	response.b.Add(invInertia2.b);
	response.c.Add(invInertia1.c);
	response.c.Add(invInertia2.c);

	// How fast the two would turn against each other after this frame.
	float seconds = datTimeManager::GetSeconds();
	float invSeconds = datTimeManager::GetInvSeconds();
	Vector3 impulse, torque, angImpulse1, angImpulse2, arm, velocity1, velocity2, velocity;
	impulse.Scale(force, seconds);
	ICS1->GetTorque(invSeconds, torque);
	angImpulse1.Scale(torque, seconds);
	ICS2->GetTorque(invSeconds, torque);
	angImpulse2.Scale(torque, seconds);
	arm.Subtract(PremultipliedOffset, ICS1->Matrix.d);
	angImpulse1.Add(arm % impulse);
	arm.Subtract(PremultipliedOffset, ICS2->Matrix.d);
	angImpulse2.Subtract(arm % impulse);
	velocity1.Dot3x3(angImpulse1, invInertia1);
	velocity2.Dot3x3(angImpulse2, invInertia2);
	velocity.Subtract(velocity1, velocity2);

	Vector3 push;
	if (lean != 0.0f) {
		float speed = velocity.Dot(leanAxis);
		if (speed > 0.0f)
			lean += speed;
		Vector3 pushed;
		pushed.Dot3x3(leanAxis, response);
		float scale = pushed.Dot(leanAxis);
		if (scale != 0.0f)
			scale = lean / scale;
		push = leanAxis * (scale * (LeanElasticity + 1.0f));
	} else
		push.Zero();
	if (roll != 0.0f) {
		float speed = velocity.Dot(rollAxis);
		if ((roll > 0.0f && speed > 0.0f) || (roll <= 0.0f && speed < 0.0f))
			roll += speed;
		Vector3 pushed;
		pushed.Dot3x3(rollAxis, response);
		float scale = pushed.Dot(rollAxis);
		if (scale != 0.0f)
			scale = roll / scale;
		push += rollAxis * (scale * (RollElasticity + 1.0f));
	}
	ICS1->AddAngImpulse(-push);
	ICS2->AddAngImpulse(push);

	Vector3 acceleration;
	acceleration.Dot3x3(push, turn);
	acceleration.Scale(invSeconds);
	Vector3 extra;
	extra.Dot3x3(acceleration, massMatrix);
	force.Add(extra);
}

// 10 compiles. 1,185 instructions against 1,183, frame 0x3E0 against 0x3D0; 123 lines of the comparison differ. Equal up to the last turn.Dot3x3 of the
// first object and nearly everywhere after it: retail keeps turn.x and turn.y of that one in memory (ours y and z), multiplies the velocity by the
// time before it is stored, loads force before turn in the two cross products and stores force.x after the Add in the branch for the turning.
// What helped most was a vector of its own for each purpose (offset1 and offset2 were first force and step). Round 8: the
// same for the two torques (push) helps too, for the velocity it does not.
// Static members of dgTrailerJoint, our names.
static float MinRoll = -0.1745f;		// 0x00673E60
static float MaxRoll = 0.1745f;		// 0x00673E64
static float MaxDistance = 0.075f;	// 0x00673E84
static float BreakForce;			// 0x006C5214, in 10,000 N; 0 for a joint that does not break

// Round 8, later: `invSeconds * 0.33333334f` in the call leaves 1,012 lines (82 without the stack offsets), frame still 0x3D8 for 0x3D0.
// 6 variants more (push with Cross(a, b) or %, its own arm, order of arm1/arm2 and of the vectors, GetSeconds twice): none better.
// The stack slots differ from the start. Limit reached.
// 0x00572840
void dgTrailerJoint::Update()
{
	if (Flags & FLAG_BROKEN)
		return;

	Matrix34 matrix1, matrix2, transpose1, transpose2;
	matrix1.Set3x3(ICS1->GetMatrix());
	matrix1.d.Zero();
	matrix2.Set3x3(ICS2->GetMatrix());
	matrix2.d.Zero();
	transpose1.Set(matrix1);
	transpose1.Transpose();
	transpose2.Set(matrix2);
	transpose2.Transpose();

	Matrix34 mass, response;
	ICS1->GetInvMassMatrix(PremultipliedOffset, mass, true);
	ICS2->GetInvMassMatrix(PremultipliedOffset, response, true);
	mass.Add(response);
	mass.Inverse();

	Vector3 force, step;
	Matrix34 arm1, arm2;
	Vector3 offset1, offset2;
	offset1.Subtract(PremultipliedOffset, ICS1->Matrix.d);
	offset2.Subtract(PremultipliedOffset, ICS2->Matrix.d);
	MakeCrossProduct(arm1, offset1);
	arm1.d.Zero();
	MakeCrossProduct(arm2, offset2);
	arm2.d.Zero();

	Matrix34 inertia1, inertia2, invInertia1, invInertia2, product;
	const Vector3 &angInertia1 = ICS1->AngInertia;
	inertia1.MakeScale(angInertia1.x, angInertia1.y, angInertia1.z);
	inertia1.d.Zero();
	product.Dot3x3(transpose1, inertia1);
	product.d.Zero();
	inertia1.Dot3x3(product, matrix1);
	inertia1.d.Zero();
	invInertia1.Set(inertia1);
	invInertia1.Inverse();
	const Vector3 &angInertia2 = ICS2->AngInertia;
	inertia2.MakeScale(angInertia2.x, angInertia2.y, angInertia2.z);
	inertia2.d.Zero();
	product.Dot3x3(transpose2, inertia2);
	inertia2.Dot3x3(product, matrix2);
	invInertia2.Set(inertia2);
	invInertia2.Inverse();

	float lean = 0.0f;
	float leanVelocity = 0.0f;
	Vector3 axis(1.0f, 0.0f, 0.0f);
	float roll = 0.0f;
	float rollVelocity = 0.0f;
	Matrix34 rotated1, rotated2;
	if (Flags & FLAG_FORCE) {
		Matrix34 rotatedTranspose1, rotatedTranspose2;
		rotated2.d.Zero();
		rotated2.Dot3x3(Rotate2, matrix2);
		rotated1.d.Zero();
		rotated1.Dot3x3(Rotate1, matrix1);
		rotatedTranspose1.Transpose(rotated1);
		rotatedTranspose2.Transpose(rotated2);
		DoJointTorque(rotated1, rotatedTranspose1, rotated2, rotatedTranspose2, lean, leanVelocity, axis, roll, rollVelocity);
	}

	// How the joint would move apart without a force: the acceleration of its point on the second object minus that on the first one.
	float invSeconds = datTimeManager::GetInvSeconds();
	Vector3 force1, torque1, force2, torque2;
	ICS1->GetForce(invSeconds, force1);
	ICS1->GetTorque(invSeconds, torque1);
	ICS2->GetForce(invSeconds, force2);
	ICS2->GetTorque(invSeconds, torque2);

	Vector3 acceleration, turn;
	acceleration.Scale(force2, ICS2->InvMass);
	turn.Cross(ICS2->AngVelocity, offset2);
	step.Cross(ICS2->AngVelocity, turn);
	acceleration.Add(step, acceleration);
	step.Dot3x3(ICS2->AngVelocity, inertia2);
	turn.Cross(ICS2->AngVelocity, step);
	step.Subtract(torque2, turn);
	turn.Dot3x3(step, invInertia2);
	step.Dot3x3(turn, arm2);
	acceleration.Add(step, acceleration);

	acceleration.SubtractScaled(force1, ICS1->InvMass);
	turn.Cross(ICS1->AngVelocity, offset1);
	step.Cross(ICS1->AngVelocity, turn);
	acceleration.Subtract(step);
	step.Dot3x3(ICS1->AngVelocity, inertia1);
	turn.Cross(ICS1->AngVelocity, step);
	step.Subtract(torque1, turn);
	turn.Dot3x3(step, invInertia1);
	step.Dot3x3(turn, arm1);
	acceleration.Subtract(step);

	Vector3 velocity1, velocity2;
	ICS1->GetLocalVelocity(PremultipliedOffset, velocity1, 0);
	ICS2->GetLocalVelocity(PremultipliedOffset, velocity2, 0);
	turn.Subtract(velocity2, velocity1);
	turn.Scale(invSeconds * 0.33333334f);
	acceleration.Add(turn);
	force.Dot3x3(acceleration, mass);

	if (Flags & FLAG_FORCE) {
		int isLimited = 0;
		float leanPush = 0.0f;
		float rollPush = 0.0f;
		if (lean >= LeanLimit) {
			leanPush = (lean - LeanLimit) * 3.0f + leanVelocity;
			if (leanPush <= 0.0f)
				leanPush = 0.0f;
			else
				isLimited = 1;
		}
		if (roll > MaxRoll) {
			rollPush = (roll - MaxRoll) * 3.0f + rollVelocity;
			if (rollPush <= 0.0f)
				rollPush = 0.0f;
			else
				isLimited = 1;
		} else if (roll < MinRoll) {
			rollPush = (roll - MinRoll) * 3.0f + rollVelocity;
			if (rollPush >= 0.0f)
				rollPush = 0.0f;
			else
				isLimited = 1;
		}
		if (isLimited)
			DoJointLimits(leanPush, axis, rollPush, rotated2.c, force, mass, invInertia1, invInertia2, arm1, arm2);
	}
	if (BreakForce > 0.0f) {
		float limit = BreakForce * 10000.0f;
		if (force.Mag2() > limit * limit)
			BreakJoint();
	}

	Vector3 push;
	push.Subtract(PremultipliedOffset, ICS1->Matrix.d);
	push.Cross(force);
	ICS1->AddTorque(push);
	push.Subtract(ICS2->Matrix.d, PremultipliedOffset);
	push.Cross(force);
	ICS2->AddTorque(push);

	// Both turn during this frame: the force as the mean of its directions in that time.
	acceleration.Add(ICS1->AngVelocity, ICS2->AngVelocity);
	float seconds = datTimeManager::GetSeconds();
	acceleration.Scale(seconds * 0.5f);
	float angle2 = acceleration.Mag2();
	if (angle2 > 0.00001f) {
		float angle = sqrtf(angle2);
		float invAngle = 1.0f / angle;
		axis.Scale(acceleration, invAngle);
		float halfAngle = angle * 0.5f;
		// This has still the response of the second object, so it is no rotation: probably meant as MakeRotateUnitAxis.
		response.RotateUnitAxis(axis, halfAngle);
		Vector3 along;
		float size = axis.Dot(force);
		along.x = axis.x * size;
		turn.x = force.x - along.x;
		along.y = axis.y * size;
		turn.y = force.y - along.y;
		along.z = axis.z * size;
		turn.z = force.z - along.z;
		response.Transform3x3(turn, step);
		force.Add(step, along);
		float scale;
		if (angle2 < 1.0f)
			scale = 1.0f - angle2 * (1.0f / 24.0f);
		else
			scale = sinf(halfAngle) * invAngle * 2.0f;
		force.Scale(scale);
	}
	Vector3 impulse;
	impulse.Scale(force, seconds);
	ICS1->AddImpulse(impulse);
	impulse.Negate();
	ICS2->AddImpulse(impulse);

	// The joint is now between the two points that should be one; if they are too far apart both objects move.
	Vector3 point;
	ICS1->Matrix.Transform(Offset1, point);
	ICS2->Matrix.Transform(Offset2, axis);
	step.Add(axis, point);
	step.Scale(0.5f);
	PremultipliedOffset.Set(step);
	step.Subtract(axis, point);
	float distance2 = step.Mag2();
	if (distance2 > MaxDistance * MaxDistance) {
		float distance = sqrtf(distance2);
		step.Scale(1.0f / distance);
		step.Scale((distance - MaxDistance) * 0.5f);
		Vector3 position;
		position.Add(ICS1->Matrix.d, step);
		ICS1->Matrix.d.Set(position);
		position.Subtract(ICS2->Matrix.d, step);
		ICS2->Matrix.d.Set(position);
	}
}
