// The file name and all names in it are ours, see the header.
#include "ph/constrainedics.h"
#include "ph/impact.h"
#include "ph/mathinertia.h"
#include "vector/matrix34.h"
#include <math.h>

// 0x00596AD0
phConstrainedICS::phConstrainedICS()
{
	TranslationDOF = 3;
	RotationDOF = 3;
	TranslationDir.Set(0.0f, 1.0f, 0.0f);
	RotationDir.Set(0.0f, 1.0f, 0.0f);
	Start.Identity();
	HasRotationLimit = false;
	RotationLimit = 0.5f * PI;
	LimitElasticity = 0.2f;
}

// 0x00596B50
void phConstrainedICS::SetTranslationDOF(int dof, const Vector3 &dir)
{
	TranslationDOF = dof;
	TranslationDir.Set(dir);
}

// 0x00596B80
void phConstrainedICS::SetRotationDOF(int dof, const Vector3 &dir)
{
	RotationDOF = dof;
	RotationDir.Set(dir);
}

// 0x00596BB0
void phConstrainedICS::SetRotationLimit(float limit, const Matrix34 *start)
{
	RotationLimit = limit;
	if (start)
		Start.FromMatrix34(*start);
	else
		Start.FromMatrix34(Matrix);
	HasRotationLimit = true;
}

// 0x005972E0
void phConstrainedICS::MoveICS()
{
	if (TranslationDOF > 0) {
		Vector3 push(LastPush);
		if (TranslationDOF == 1)
			push.Scale(TranslationDir, LastPush.Dot(TranslationDir));
		else if (TranslationDOF == 2)
			push.SubtractScaled(TranslationDir, TranslationDir.Dot(LastPush));
		Matrix.d.Add(push);
		FramePush.Add(push);
		LastPush.Zero();
	}
}

// 0x00597420
float phConstrainedICS::GetTurnedAngle(Quaternion &orient) const
{
	orient.FromMatrix34(Matrix);
	orient.MakeClosest(Start);
	return orient.Angle(Start);
}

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
		acceleration.Add(linear, acceleration);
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
		acceleration.Add(turn, acceleration);
	} else if (RotationDOF == 3) {
		torque.Cross(AngMomentum, AngVelocity);
		torque.Add(Torque, torque);
		float x = torque.Dot(Matrix.a) * InvAngInertia.x;
		float y = torque.Dot(Matrix.b) * InvAngInertia.y;
		float z = torque.Dot(Matrix.c) * InvAngInertia.z;
		turn.Scale(Matrix.a, x);
		turn.AddScaled(Matrix.b, y);
		turn.AddScaled(Matrix.c, z);
		turn.Cross(offset);
		acceleration.Add(turn, acceleration);
	}
}
