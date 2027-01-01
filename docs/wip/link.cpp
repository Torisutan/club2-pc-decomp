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
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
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

// Differs in the order of the squares in two Mag2() and one product. 11 variants.
// Round 8: offset.Length2() (sum through the helper DotProduct) leaves 6 lines: the place of the last square of offset2. 16 variants.
// Round 9: turn.Length2() and axis.DotProduct(push) leave 4 lines. 4 variants by hand.
// Round 9 (5 more): Mag2 with three floats for turn and offset: 26 lines or more.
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
			float offset2 = offset.Length2();
			if (offset2 > 0.0f) {
				Vector3 turn;
				turn.Set(offset);
				turn.Cross(push);
				if (turn.Length2() > offset2 * push2 * 0.03f) {
					Vector3 axis;
					state.GetAxis(axis);
					float along = axis.DotProduct(push);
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
