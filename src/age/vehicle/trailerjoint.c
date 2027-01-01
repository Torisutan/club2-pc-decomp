// The file name is trailerjoint in the Midtown Madness 2 linker map. For the names see the header.
#include "vehicle/trailerjoint.h"
#include "vector/mathutil.h"

float dgTrailerJoint::LeanLimit = 25.0f * 0.01745f;
float dgTrailerJoint::LeanElasticity = 1.0f;
float dgTrailerJoint::RollElasticity;
float dgTrailerJoint::LeanFriction1 = 2.0f;
float dgTrailerJoint::LeanFriction2 = 2.0f;
float dgTrailerJoint::LeanFriction3 = 0.9f;
float dgTrailerJoint::RollFriction1 = 2.0f;
float dgTrailerJoint::RollFriction2 = 0.1f;
float dgTrailerJoint::RollFriction3 = 2.0f;
float dgTrailerJoint::FreeLean = 0.05f;
float dgTrailerJoint::FreeRoll = 0.1f;
float dgTrailerJoint::Unknown006C521C;

// 0x005714B0
dgTrailerJoint::dgTrailerJoint()
{
}

// 0x005714D0
bool dgTrailerJoint::IsBroken() const
{
	return Flags & FLAG_BROKEN;
}

// 0x005714E0
dgTrailerJoint::~dgTrailerJoint()
{
}

// 0x005714F0
void dgTrailerJoint::SetJointForceFlag()
{
	if (LeanFriction1 != 0.0f || LeanFriction2 != 0.0f || LeanFriction3 != 0.0f
		|| RollFriction1 != 0.0f || RollFriction2 != 0.0f || RollFriction3 != 0.0f || LeanLimit < PI)
		Flags |= FLAG_FORCE;
	else
		Flags &= ~FLAG_FORCE;
}

// 0x00571580
void dgTrailerJoint::BreakJoint()
{
	Flags |= FLAG_BROKEN;
}

// 0x00571590
void dgTrailerJoint::UnbreakJoint()
{
	Flags &= ~FLAG_BROKEN;
}

// The matrix that turns a vector u into the cross product u x v. Our name.
static inline void MakeCrossProduct(Matrix34 &matrix, const Vector3 &v)
{
	matrix.a.Set(0.0f, -v.z, v.y);
	matrix.b.Set(v.z, 0.0f, -v.x);
	matrix.c.Set(-v.y, v.x, 0.0f);
}

// The hitch passes a part of what hits one of the two on to the other one.
// 0x005723D0
void dgTrailerJoint::ComputeInvMassMatrix(const phInertialCS *ics, Matrix34 &matrix, const Vector3 &position) const
{
	ics->GetInvMassMatrix(position, matrix, true);

	Matrix34 joint, response;
	ICS1->GetInvMassMatrix(PremultipliedOffset, joint, true);
	ICS2->GetInvMassMatrix(PremultipliedOffset, response, true);
	joint.a.Add(response.a);
	joint.b.Add(response.b);
	joint.c.Add(response.c);
	joint.Inverse();

	Matrix34 jointArm, arm, transposed;
	MakeCrossProduct(jointArm, PremultipliedOffset - ics->Matrix.d);
	MakeCrossProduct(arm, position - ics->Matrix.d);
	response.Dot3x3(ics->Matrix, arm);
	response.a.Scale(ics->InvAngInertia.x);
	response.b.Scale(ics->InvAngInertia.y);
	response.c.Scale(ics->InvAngInertia.z);
	transposed.Transpose(ics->Matrix);
	arm.Dot3x3(transposed, response);
	transposed.Transpose(jointArm);
	response.Dot3x3(transposed, arm);
	response.a.x += ics->InvMass;
	response.b.y += ics->InvMass;
	response.c.z += ics->InvMass;

	arm.Dot3x3(joint, response);
	transposed.Transpose(response);
	response.Dot3x3(transposed, arm);
	matrix.a.Subtract(response.a);
	matrix.b.Subtract(response.b);
	matrix.c.Subtract(response.c);
	matrix.d.Zero();
}

// 0x00572720
void dgTrailerJoint::Init(phJointedInertialCS *ics1, phJointedInertialCS *ics2, const Vector3 &offset1, const Vector3 &offset2)
{
	Offset1.Set(offset1);
	Offset2.Set(offset2);
	Flags = FLAG_FORCE;
	SetJointForceFlag();
	Rotate1.Identity();
	Rotate2.Identity();
	phJoint::Init(ics1, ics2, Offset1, Offset2);
	Flags = 0;
}

// 0x00572810
void dgTrailerJoint::Reset()
{
	UnbreakJoint();
	phJoint::Reset();
	if (ICS1)
		ICS1->Matrix.Transform(Offset1, PremultipliedOffset);
}
