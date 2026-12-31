// Not exact: functions of src/age/vehicle/wheelptx.c.
#include "vehicle/wheelptx.h"
#include "vehicle/sim.h"
#include "vehicle/wheel.h"
#include "core/new.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "fx/birth.h"
#include "gfx/texture.h"
#include "ph/material.h"
#include "vector/mathutil.h"

// 0x005672B0 is far from exact: the exe has the error block in line and inlines Clamp and Dot3x3, ours calls them. Without the
// return after Errorf they are inlined.
// 0x005672B0
void vehWheelPtx::Blast(vehWheel *wheel, int ruleIndex, int effect)
{
	if (!wheel || ruleIndex < 0 || ruleIndex >= RuleCount || effect < 0 || effect >= EffectCount) {
		Errorf("vehWheelPtx::Blast() -- Parameter out of range.");
		return;
	}

	asBirthRule *rule = Rule[ruleIndex];
	Vector3 oldVelocity = rule->Velocity;
	float oldRadius = rule->Radius;

	float scale;
	if (wheel->SuspensionForce < wheel->NormalLoad)
		scale = (wheel->SuspensionForce / wheel->NormalLoad + 1.0f) * 0.25f;
	else {
		scale = ((wheel->SuspensionForce - wheel->NormalLoad) / (wheel->SuspensionSpring * wheel->SuspensionLimit) + 1.0f) * 0.5f;
		if (scale > 1.0f)
			scale = 1.0f;
	}
	float radius = oldRadius * scale;

	float slip = Clamp(-wheel->SlipVelocity, -oldVelocity.z, oldVelocity.z);
	float lift = Clamp(fabsf(wheel->AngVelocity) * wheel->Radius, -oldVelocity.y, oldVelocity.y);
	float slide = Clamp(wheel->LatVelocity, -oldVelocity.x, oldVelocity.x);

	Vector3 velocity(slide + wheel->LatVelocity, lift + wheel->VertVelocity, slip - wheel->LongVelocity);
	velocity.Dot3x3(velocity, wheel->ContactMatrix);
	rule->Position.AddScaled(wheel->ContactMatrix.d, velocity, -datTimeManager::GetSeconds());
	rule->Radius = radius;
	rule->Velocity = velocity;

	SpewCount[effect] += rule->InitialBlast * datTimeManager::GetSeconds() * scale;
	int count = (int)SpewCount[effect];
	if (count >= 1) {
		velocity.InvScale((float)count);
		for (int i = 0; i < count; i++) {
			Particles.Blast(1, rule);
			rule->Position.AddScaled(velocity, datTimeManager::GetSeconds());
		}
	}
	SpewCount[effect] -= count;
	rule->Velocity = oldVelocity;
	rule->Radius = oldRadius;
}
