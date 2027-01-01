// Not exact: mcPlayer::UpdateRemote of src/mcgame/player.c, 47 lines of the disassembly. The operations are the same. Retail puts the block
// that corrects a part of the velocity (from 0x00469A2A) behind the block that takes over the rotation, and keeps the error of the velocity
// on the x87 stack for it. The x product of the dot product of the rotations has its operands the other way round.
#include "mcgame/player.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "mcgame/cardamage.h"
#include "mcgame/carpickups.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "ph/collider.h"
#include "vector/mathutil.h"

// UpdateRemote: 4 lines, only the two factors of the x product in rotation.Dot are swapped. velocityDelta.Mag() is written twice: that is what
// leaves the float on the x87 stack (late fstp st(0)) in the exe. Tried for the product: goalRotation.Dot, MakeClosest (is not expanded), written
// out in both orders, a local for the result, the order of the declarations; 18 variants in all.
// Moves the car of another player towards where its machine says that it is.
// Round 10: CurrentRace.Unknown15C in a local: 12 lines.
// 0x00469590
void mcPlayer::UpdateRemote()
{
	if (CurrentRace.Unknown15C == Index)
		return;
	const mcNetSettings *settings = NETMGR->Players[Index].Smoothing.Settings;
	if (!StateValid)
		return;

	Matrix34 current;
	current.Set(Car->Sim->GetICS()->Matrix);
	Matrix34 goal;
	State.Position.ToMatrix34(goal);
	Vector3 velocity;
	velocity.Set(Car->Sim->GetICS()->Velocity);
	Vector3 goalVelocity;
	goalVelocity.Set(State.Velocity);
	bool moved = false;
	bool velocityChanged = false;

	// The other machine says that the two cars touch, this one does not.
	mcPlayer *local = GetPlayer(CurrentRace.Unknown15C);
	if (State.Collisions & (1 << CurrentRace.Unknown15C) && !(((mcCarDamage *)local->Car->Damage)->Collisions & (1 << Index)) &&
		local->Car->Pickups->HasFlag && local->Car->Pickups->CanLoseFlag()) {
		FlagTime = 1.0f;
		FlagPlayers |= 1 << Index;
	}

	Vector3 delta;
	if (FlagTime > 0.0f && FlagPlayers & (1 << Index)) {
		FlagTime -= datTimeManager::GetSeconds();
		if (!(((mcCarDamage *)local->Car->Damage)->Collisions & (1 << Index)) && local->Car->Pickups->HasFlag &&
			local->Car->Pickups->CanLoseFlag()) {
			delta.Subtract(local->GetMatrix().d, current.d);
			if (delta.Dot(velocity) > 0.0f) {
				delta.Normalize();
				delta.y = 0.0f;
				velocity.AddScaled(delta, 5.0f * MPH);
				velocityChanged = true;
				// Retail calls both and does not use the results: probably what is left of a message.
				goalVelocity.Mag();
				velocity.Mag();
			}
		} else {
			FlagPlayers &= ~(1 << Index);
		}
	} else {
		FlagPlayers &= ~(1 << Index);
	}

	if (!velocityChanged) {
		Vector3 positionDelta;
		positionDelta.Subtract(goal.d, current.d);
		float error = positionDelta.Mag();
		if (settings->Position.Snap && error > settings->Position.SnapLimit) {
			current.Set(goal);
			moved = true;
		} else if (settings->Position.Smooth && error > settings->Position.SmoothLimit) {
			Vector3 position;
			position.Set(current.d);
			position.AddScaled(positionDelta, settings->Position.GetPart(error));
			current.d.Set(position);
			moved = true;
		}

		Vector3 velocityDelta;
		velocityDelta.Subtract(goalVelocity, velocity);
		float speedError = velocityDelta.Mag();
		if (settings->Velocity.Snap && speedError > settings->Velocity.SnapLimit) {
			velocity.Set(goalVelocity);
			velocityChanged = true;
		} else if (settings->Velocity.Smooth && velocityDelta.Mag() > settings->Velocity.SmoothLimit) {
			velocity.AddScaled(velocityDelta, settings->Velocity.GetPart(speedError));
			velocityChanged = true;
		}
	}

	Quaternion rotation;
	rotation.FromMatrix34(current);
	Quaternion goalRotation;
	goalRotation.FromMatrix34(goal);
	if (rotation.Dot(goalRotation) < 0.0f)
		rotation.Negate();
	float angle = goalRotation.Angle(rotation);
	if (settings->SnapRotation && angle > settings->RotationSnapLimit) {
		current.Set3x3(goal);
		moved = true;
	} else if (settings->SmoothRotation && angle > settings->RotationSmoothLimit) {
		rotation.Slerp(((angle > 0.0f ? 1.0f : -1.0f) * settings->RotationQuadratic * angle + settings->RotationLinear) * angle +
			settings->RotationConstant, rotation, goalRotation);
		current.FromQuaternion(rotation);
		moved = true;
	}

	if (moved) {
		if (current.Determinant3x3() == 0.0f) {
			Warningf("Determinant==0 for player");
			current.FUN_00607280(0.99f);
		}
		Car->Sim->SetMatrix(current);
		Car->Sim->UpdateInstMatrix();
		Car->Sim->Collider->SetLastMatrix(Car->Sim->GetMatrix());
	}
	if (velocityChanged)
		Car->Sim->GetICS()->SetVelocity(velocity);
}
