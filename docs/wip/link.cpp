// Not exact yet, from src/age/ph/link.cpp.
#include "ph/link.h"

// phBallLink::GetLocalVelocity: retail keeps y and z of turn on the x87 stack for the tests and the cross product, ours stores
// z. 10 variants.
// 0x0059B200
void phBallLink::GetLocalVelocity(const phLinkState *states, const Vector3 &position, const Vector3 &angVelocity,
	Vector3 &velocity) const
{
	const phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		Vector3 turn;
		turn.Set(state.AngVelocity);
		turn.Subtract(angVelocity);
		if (turn.IsNonZero()) {
			Vector3 offset;
			offset.Set(position);
			offset.Subtract(state.Global.Position);
			turn.Cross(offset);
			velocity.Add(turn);
		}
	}
	phLink::GetLocalVelocity(states, position, angVelocity, velocity);
}

// Differs in the operand order of two sums (8 instructions). About 12 variants.
// 0x0059AEE0
void phBallLink::GetInvMassMatrix(const phLinkState *states, const Vector3 &position, Matrix34 &matrix, const Vector3 &normal) const
{
	const phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		bool canTurn = true;
		if (state.IsAtLimit) {
			Vector3 turn;
			turn.Set(position);
			turn.Subtract(state.Global.Position);
			turn.Cross(normal);
			Vector3 local;
			state.Parent->Rotation.InverseTransform(turn, local);
			CenterOrient.InverseTransform(local, turn);
			Vector3 axis(state.Relative.x, state.Relative.y, state.Relative.z);
			axis.Normalize();
			float speed = turn.Dot(axis);
			if (speed > 0.0f) {
				// It cannot turn on round this axis.
				turn.SubtractScaled(axis, speed);
				CenterOrient.Transform(turn, local);
				state.Parent->Rotation.Transform(local, turn);
				Vector3 offset;
				offset.Set(position);
				offset.Subtract(state.Global.Position);
				turn.Cross(offset);
				offset.Scale(turn, Flex);
				matrix.a.AddScaled(turn, offset.x);
				matrix.b.AddScaled(turn, offset.y);
				matrix.c.AddScaled(turn, offset.z);
				canTurn = false;
			}
		}
		if (canTurn) {
			Vector3 offset;
			offset.Set(position);
			offset.Subtract(state.Global.Position);
			float xx = offset.x * Flex * offset.x;
			float yy = offset.y * Flex * offset.y;
			float zz = offset.z * Flex * offset.z;
			matrix.a.x += yy + zz;
			matrix.b.y += xx + zz;
			matrix.c.z += xx + yy;
			float xy = offset.y * Flex * offset.x;
			float xz = offset.z * Flex * offset.x;
			float yz = offset.z * Flex * offset.y;
			matrix.a.y -= xy;
			matrix.b.x -= xy;
			matrix.a.z -= xz;
			matrix.c.x -= xz;
			matrix.b.z -= yz;
			matrix.c.y -= yz;
		}
	}
	phLink::GetInvMassMatrix(states, position, matrix, normal);
}

// Differs in the order of two squares in offset.Mag2(). 10 variants.
// 0x0059B4F0
void phBallLink::Push(phLinkState *states, Vector3 &push, const Vector3 &position) const
{
	phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		float push2 = push.Mag2();
		if (push2 > 0.0f) {
			Vector3 offset;
			offset.Set(position);
			offset.Subtract(state.Global.Position);
			float offset2 = offset.Mag2();
			if (offset2 > 0.0f) {
				Vector3 turn;
				turn.Set(offset);
				turn.Cross(push);
				if (turn.Mag2() > offset2 * push2 * 0.03f) {
					turn.InvScale(offset2);
					Vector3 local;
					state.Global.Rotation.InverseTransform(turn, local);
					Quaternion rotation;
					rotation.FromRotation(local);
					rotation.Multiply(state.Relative);
					if (fabsf(rotation.w) <= CosLimit) {
						Vector3 axis;
						axis.Set(rotation.x, rotation.y, rotation.z);
						if (rotation.w < 0.0f)
							axis.Negate();
						axis.Normalize();
						Quaternion limit;
						// The original has x in place of z here.
						limit.Set(axis.x * SinLimit, axis.y * SinLimit, axis.x * SinLimit, CosLimit);
						rotation.Conjugate();
						rotation.PreMultiply(limit);
						turn.Set(rotation.x, rotation.y, rotation.z);
						CenterOrient.Transform(turn, axis);
						state.Parent->Rotation.Transform(axis, turn);
						turn.Scale(rotation.GetAngle() / sqrtf(turn.Mag()));	// sic, one root too many
					}
					Vector3 move;
					move.Set(turn);
					move.Cross(offset);
					if (move.Dot(push) > 0.0f) {
						float turn2 = turn.Mag2();
						if (turn2 > MAX_TURN * MAX_TURN)
							turn.Scale(MAX_TURN / sqrtf(turn2));
						state.Push.FUN_00609b80(turn);
						move.Cross(turn, offset);
						push.Scale(1.0f - move.Dot(push) / push2);
						offset.Add(position, move);
						phLink::Push(states, push, offset);
						return;
					}
				}
			}
		}
	}
	phLink::Push(states, push, position);
}

// Differs in two swapped registers (ecx, edx) of the sign test. 8 variants.
// 0x0059BE40
void phElbowLink::GetInvMassMatrix(const phLinkState *states, const Vector3 &position, Matrix34 &matrix, const Vector3 &normal) const
{
	const phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		Vector3 axis;
		state.GetAxis(axis);
		bool canTurn = true;
		if (state.IsAtLimit) {
			Vector3 turn;
			turn.Set(position);
			turn.Subtract(state.Global.Position);
			turn.Cross(normal);
			canTurn = !SameSign(turn.Dot(axis), state.Relative.x - CenterAngle);
		}
		if (canTurn) {
			Vector3 offset;
			offset.Set(position);
			offset.Subtract(state.Global.Position);
			axis.Cross(offset);
			offset.Scale(axis, Flex);
			matrix.a.AddScaled(axis, offset.x);
			matrix.b.AddScaled(axis, offset.y);
			matrix.c.AddScaled(axis, offset.z);
		}
	}
	phLink::GetInvMassMatrix(states, position, matrix, normal);
}

// Differs in the order of the squares in two Mag2() and one product. 11 variants.
// 0x0059C340
void phElbowLink::Push(phLinkState *states, Vector3 &push, const Vector3 &position) const
{
	phLinkState &state = states[Index];
	if (Flex > 0.0f) {
		float push2 = push.Mag2();
		if (push2 > 0.0f) {
			Vector3 offset;
			offset.Set(position);
			offset.Subtract(state.Global.Position);
			float offset2 = offset.Mag2();
			if (offset2 > 0.0f) {
				Vector3 turn;
				turn.Set(offset);
				turn.Cross(push);
				if (turn.Mag2() > offset2 * push2 * 0.03f) {
					Vector3 axis;
					state.GetAxis(axis);
					float along = axis.Dot(push);
					if (along * along > push2 * 0.03f) {
						turn.InvScale(offset2);
						float angle = turn.Dot(axis);
						float turned = state.Relative.x + angle - CenterAngle;
						if (turned < -AngleLimit || turned > AngleLimit)
							angle -= turned - AngleLimit;
						angle = Clamp(angle, -MAX_TURN, MAX_TURN);
						Vector3 move;
						move.Scale(axis, angle);
						move.Cross(offset);
						float moved = move.Dot(push);
						if (moved != 0.0f) {
							AddPush(state, angle);
							push.Scale(1.0f - moved / push2);
							offset.Add(position, move);
							phLink::Push(states, push, offset);
							return;
						}
					}
				}
			}
		}
	}
	phLink::Push(states, push, position);
}
