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
