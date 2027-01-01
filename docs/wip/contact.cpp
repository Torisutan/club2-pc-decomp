// phContact::GetForce: registers and the order of the comparison differ. How the result is returned is not settled.
#include "ph/contact.h"

// Round 7 (5 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x005900A0
Vector3 phContact::GetForce(const Vector3 *extra) const
{
	Vector3 move;
	move.Scale(Normal, Unknown58);
	move.Add(Unknown5C);
	if (extra)
		move.Subtract(*extra);
	move.Scale(Spring);
	if ((Unknown58 + 1.0f) * 0.0001f * Spring >= -move.Dot(Normal))
		return Vector3(move.x, move.y, move.z);
	return Vector3(ORIGIN.x, ORIGIN.y, ORIGIN.z);
}

// 7 compiles. 1,071 instructions against 1,074, 641 lines of the comparison differ, most of them because of one register: retail keeps 0 in ebx to
// the end and loads velocityB each time, this keeps velocityB in ebx. Otherwise only the order of terms or factors (Friction * Unknown58).
#include "data/timemgr.h"
#include "vector/mathutil.h"

inline float Square(float x)
{
	return x * x;
}

// Round 9: Length2()/DotProduct() in places: 568 lines.
// 0x00590630
bool phContact::CalcContactForce(const phImpact *impact, int index, const Vector3 &velocity, const Vector3 &velocityA, const Vector3 &velocityB,
	bool isFirst, Vector3 &force, Matrix34 &gradient, float *damping, float seconds, float invSeconds)
{
	if (impact && GetInstA(*impact) != InstA)
		Flip();
	float damp = LastSeconds;
	if (impact) {
		const phImpactContact &contact = impact->Contacts[index];
		Position.Set(contact.PositionA);
		Normal.Set(contact.Normal);
		A.Set(impact->ColliderA, impact->GetInstA(-1));
		B.Set(impact->ColliderB, impact->InstB);
		if (State != NONE) {
			// The same length along the new plane.
			Vector3 slide;
			slide.Scale(Normal, -Normal.Dot(Unknown5C));
			slide.Add(Unknown5C);
			float mag2 = slide.Mag2();
			if (mag2 == 0.0f)
				Unknown5C.Zero();
			else
				Unknown5C.Scale(slide, sqrtf(Unknown5C.Length2() / mag2));
		}
	}

	float speed = velocity.DotProduct(Normal);
	float move = speed * damp;
	Vector3 along(Normal);
	along.Scale(speed);
	Vector3 difference(velocity);
	difference.Subtract(along);
	if (impact) {
		float depth = impact->Contacts[index].Depth;
		Unknown58 = depth;
		if (LastState == NONE)
			Unknown5C.Zero();
		else if (LastState == STARTED && -move > depth)
			difference.Scale(-(depth / move));
	} else {
		float depth = Unknown58 - move;
		Unknown58 = depth;
		if (depth < 0.0f) {
			Unknown58 = 0.0f;
			Unknown5C.Zero();
			force.Zero();
			gradient.Zero();
			return false;
		}
		if (isFirst && datTimeManager::GetSeconds() * move > depth * seconds) {
			Unknown70 = 0.0f;
			Unknown6C = 0.0f;
			Unknown68 = 0.0f;
			Unknown74 = velocityA;
			Unknown80 = velocityB;
			Unknown8C = 0.0f;
			force.Zero();
			gradient.Zero();
			return true;
		}
	}
	Vector3 slide;
	slide.Scale(difference, damp);
	Unknown5C.Subtract(slide);
	float slide2 = Unknown5C.Mag2();
	float limit2 = Square(Unknown58 * Friction);
	bool isSliding;
	if (limit2 < slide2) {
		float scale = sqrtf(limit2 / slide2);
		slide2 = limit2;
		Unknown5C.Scale(scale);
		difference.Subtract(velocityA, velocityB);
		float normalSpeed = difference.Dot(Normal);
		if (difference.Dot(Unknown5C) <= 0.0f) {
			along.Scale(Normal, normalSpeed);
			difference = along;
		}
		isSliding = true;
	} else {
		isSliding = false;
		difference.Subtract(velocityA, velocityB);
	}

	// What the objects move in this step, and the part of it that does not go beyond the friction.
	Vector3 step(velocityA);
	step.Subtract(velocityB);
	step.Scale(seconds);
	float depthChange = step.Dot(Normal);
	step.SubtractScaled(Normal, depthChange);
	float share;
	if (depthChange > Unknown58)
		share = Unknown58 / depthChange;
	else
		share = 1.0f;
	float a = step.Mag2();
	float part;
	if (a < 1e-10f) {
		part = isSliding ? 0.0f : 1.0f;
	} else if (depthChange < 0.0f && a <= Square(depthChange * Friction)) {
		part = 1.0f;
	} else if (limit2 * 0.001f + 1e-10f > slide2) {
		part = sqrtf(a) + depthChange * Friction;
		float limit = Unknown58 * Friction;
		if (part > limit && part >= 1e-20f)
			part = limit / part;
		else
			part = 1.0f;
	} else {
		a -= Square(depthChange * Friction);
		float limit = Unknown58 * Friction;
		float b = 2.0f * (limit * Friction * depthChange - step.Dot(Unknown5C));
		float c = slide2 - Square(limit);
		float b2 = b * b;
		float root = b2 - 4.0f * (c * a);
		if (root <= 0.0f || (root - b2) * a <= 0.0f) {
			part = 0.0f;
		} else if (a <= 0.0f) {
			float slope = 2.0f * (a * share) + b;
			if (root <= Square(slope))
				part = share;
			else if (b < 0.0f)
				part = (sqrtf(root) - b) / (2.0f * a);
			else
				part = -(2.0f * c / (sqrtf(root) + b));
		} else {
			float slope = 2.0f * (a * share) - b;
			if (root >= Square(slope))
				part = share;
			else if (b > 0.0f)
				part = (sqrtf(root) + b) / (2.0f * a);
			else
				part = -(2.0f * c / (sqrtf(root) - b));
		}
	}
	if (part > share)
		part = share;

	step.Scale(part);
	depthChange *= share;
	step.AddScaled(Normal, depthChange);
	step = GetForce(&step);
	damp = Damping;
	step.AddScaled(difference, -damp);
	float stiffness = seconds * Spring + damp;
	if (Normal.Dot(step) < 0.0f) {
		share = part;
		along.Scale(Normal, step.Dot(Normal));
		step.Subtract(along);
	}
	if (part >= share) {
		float value = stiffness * share;
		gradient.a.Set(value, 0.0f, 0.0f);
		gradient.b.Set(0.0f, value, 0.0f);
		gradient.c.Set(0.0f, 0.0f, value);
	} else {
		float limit = part * 0.6f + 0.4f;
		if (limit < share)
			share = limit;
		float extra = (share - part) * stiffness;
		float rest = stiffness * share - extra;
		float x = extra * Normal.x;
		float y = extra * Normal.y;
		float z = extra * Normal.z;
		gradient.a.Set(x * Normal.x, x * Normal.y, x * Normal.z);
		gradient.b.Set(x * Normal.y, y * Normal.y, y * Normal.z);
		gradient.c.Set(x * Normal.z, y * Normal.z, z * Normal.z);
		gradient.a.x += rest;
		gradient.b.y += rest;
		gradient.c.z += rest;
	}
	gradient.d.Zero();

	float same = 0.0f;
	if (LastState == HELD) {
		phInertialCS *inertialCSA = A.GetInertialCS();
		phInertialCS *inertialCSB = B.GetInertialCS();
		if (inertialCSA && inertialCSB) {
			Vector3 changeA, changeB;
			changeA.Subtract(velocityA, Unknown74);
			changeB.Subtract(velocityB, Unknown80);
			float changeA2 = changeA.Length2();
			float changeB2 = changeB.Mag2();
			float product;
			if (changeA2 <= 1e-6f || changeB2 <= 1e-6f || (product = changeB.Dot(changeA) - 1e-6f) <= 0.0f
				|| changeA.Dot(velocityA) <= 1e-6f || changeB.Dot(velocityB) <= 1e-6f) {
				same = 0.0f;
			} else {
				same = product / ::Max(changeA2, changeB2);
				float used;
				if (same > Unknown8C) {
					used = Unknown8C;
					same = Unknown8C * 0.95f + same * 0.05f;
				} else {
					used = same;
				}
				if (used > 0.0f) {
					float normalScale = (Unknown68 - Unknown6C) * Unknown70;
					float scale = Unknown70 * Unknown68 - normalScale;
					normalScale *= used;
					scale *= used;
					Vector3 extra;
					extra.Scale(Normal, changeA.Dot(Normal));
					along.Scale(changeA, scale);
					along.AddScaled(extra, normalScale);
					inertialCSB->ApplyContactForce(along, Position);
					extra.Scale(Normal, changeB.Dot(Normal));
					along.Scale(changeB, scale);
					along.AddScaled(extra, normalScale);
					inertialCSA->ApplyContactForce(along, Position);
				}
			}
		}
	}
	Unknown70 = stiffness;
	Unknown68 = share;
	Unknown6C = part;
	Unknown74 = velocityA;
	Unknown80 = velocityB;
	Unknown8C = same;
	force.Set(step);
	*damping = damp;
	return true;
}
