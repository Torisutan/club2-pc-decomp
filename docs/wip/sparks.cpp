// Functions of src/mceffects/sparks.cpp that are not exact yet.
#include "mceffects/mceffects.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "fx/billboard.h"
#include "gfx/color.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mcgame/mcdata.h"
#include "ph/impact.h"
#include "vector/mathutil.h"
#include "vector/matrix44.h"

// 16 lines, all operands of the same sums; the rest is right since fabs() stands for fabsf(). The exe adds the squares of ownVelocity as
// x, z, y (ours z, x, y; with Vector3(x, y + 3.0f, z) for sparkVelocity x, y, z) and has normal first in two products of the dot product.
// About 45 variants: Dot/DotProduct, Mag/Length, operands swapped, order and place of the declarations, Set/Zero/=, InvScale, Add.
// Compiled alone (not at its place in the source file) the first loop differs much more.
// 0x00506DA0
void FUN_00506da0(const phImpact &impact, const phInst *inst, const Vector3 &velocity, const Matrix34 &matrix, float groundY,
	const phCollider *collider)
{
	Vector3 position;
	phCollider *own, *other;
	int ownPart, otherPart;
	if (impact.ColliderA == collider || impact.GetInstA(-1) == inst) {
		position.Set(impact.Contacts[0].PositionA);
		own = impact.ColliderA;
		other = impact.ColliderB;
		ownPart = impact.Contacts[0].PartA;
		otherPart = impact.Contacts[0].PartB;
	} else {
		position.Set(impact.Contacts[0].PositionB);
		own = impact.ColliderB;
		other = impact.ColliderA;
		ownPart = impact.Contacts[0].PartB;
		otherPart = impact.Contacts[0].PartA;
	}
	Vector3 camera(gfxRenderState::GetCamera().d.x, gfxRenderState::GetCamera().d.y, gfxRenderState::GetCamera().d.z);
	if (camera.Dist(position) > 300.0f)
		return;

	Vector3 relative;
	if (other)
		relative = velocity - other->InertialCS->Velocity;
	else
		relative = velocity;
	Vector3 normal = impact.Contacts[0].Normal;
	float speed = relative.Mag();
	int i;
	for (i = 1; i < impact.NumContacts; i++)
		normal += impact.Contacts[i].Normal;
	if (i > 1) {
		float mag = normal.Mag();
		if (mag > 0.001f)
			normal.Scale(1.0f / mag);
		else
			normal = impact.Contacts[0].Normal;
	}

	Vector3 ownVelocity(0.0f, 0.0f, 0.0f);
	Vector3 otherVelocity(0.0f, 0.0f, 0.0f);
	Matrix34 body = matrix;
	if (own && own->InertialCS)
		own->InertialCS->GetLocalVelocity(position, ownVelocity, ownPart);
	if (other && other->InertialCS)
		other->InertialCS->GetLocalVelocity(position, otherVelocity, otherPart);

	if (body.b.y < 0.3f) {
		int count = (int)ownVelocity.Mag();
		if (count > 25)
			count = 25;
		int num = impact.NumContacts;
		for (int i = 0; i < num; i++) {
			position = impact.Contacts[i].PositionA;
			Vector4 colorDeath(0.8f, 0.7f, 0.5f, 0.0f);
			Vector4 colorBirth(0.8f, 0.7f, 0.5f, 1.0f);
			Vector3 velocityVar(2.0f, 2.0f, 2.0f);
			Vector3 sparkVelocity = ownVelocity + Vector3(0.0f, 3.0f, 0.0f);
			FUN_005052b0(count / num, position, sparkVelocity, velocityVar, colorBirth, colorDeath, 1.0f,
				position.y - ownVelocity.y * datTimeManager::GetSeconds() * 2.0f, 0.2f);
		}
	}
	if (speed > 5.0f) {
		float dot = relative.Dot(normal) / speed;
		float limit = normal.y > 0.5f ? 0.7f : 0.6f;
		if (dot < limit && dot > -limit) {
			float energy = (float)fabs(ownVelocity.Mag2() - otherVelocity.Mag2()) * 6.0f;
			ownVelocity.Scale(0.8f);
			int count = (int)(energy * 0.01f);
			if (count > 50)
				count = 50;
			Vector3 velocityVar(1.0f, 6.0f, 1.0f);
			if (LocalRandom.irand(10) == 0)
				velocityVar.Set(2.0f, 12.0f, 2.0f);
			int num = impact.NumContacts;
			for (int i = 0; i < num; i++) {
				position = impact.Contacts[i].PositionA;
				Vector4 colorDeath(0.8f, 0.7f, 0.5f, 0.0f);
				Vector4 colorBirth(0.8f, 0.7f, 0.5f, 1.0f);
				FUN_005052b0(count / num, position - ownVelocity * datTimeManager::GetSeconds() * 2.0f, ownVelocity, velocityVar, colorBirth,
					colorDeath, 1.0f, groundY, 0.2f);
			}
		}
	}
}
